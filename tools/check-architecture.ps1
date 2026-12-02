# 架构静态检查
#
# 三项检查均来自 docs/dev/设计.md §7 的"必须长期维持的约束"，原本只能靠人眼：
#   1. Core.dll 的运行时不依赖里没有 VTK / OCCT 条目
#   2. 各模块的公共头文件里不出现第三方类型名
#   3. detail/*Access.h 只被允许的实现文件包含
#
# 失败时输出具体位置并以非零退出码结束，供 ctest 判定。

[CmdletBinding()]
param(
	[Parameter(Mandatory = $true)][string]$SourceDir,
	[Parameter(Mandatory = $true)][string]$BinaryDir,
	# 由 CMake 从 CMAKE_CXX_COMPILER 所在目录推导并传入，不在本脚本里写死安装路径
	[Parameter(Mandatory = $true)][string]$DumpbinPath
)

$ErrorActionPreference = 'Stop'
$failures = New-Object System.Collections.Generic.List[string]

# 归一化路径：CMake 传入的 ../ 若保留，下面的 Substring 会截错前缀
$SourceDir = [System.IO.Path]::GetFullPath($SourceDir).TrimEnd('\', '/')
$BinaryDir = [System.IO.Path]::GetFullPath($BinaryDir).TrimEnd('\', '/')

# ---- 检查 1：Core.dll 与 UserInterface.dll 不得有 VTK / OCCT 运行时依赖 ----

# Core 与引擎无关；UserInterface 是纯窗口模块，引擎接线全在 View 里。
# 两条约束都是二进制级的，只能看实际依赖表。
$engineFreeDlls = @(
	@{ Name = 'Core.dll'; Why = '设计.md §3.3 要求 Core 与引擎无关' },
	@{ Name = 'UserInterface.dll'; Why = '规划.md §2.5 要求 UserInterface 是纯窗口模块' }
)

foreach ($entry in $engineFreeDlls) {
	$dll = Join-Path $BinaryDir $entry.Name
	if (-not (Test-Path $dll)) {
		$failures.Add("找不到 $dll，无法检查 $($entry.Name) 的运行时依赖")
		continue
	}
	if (-not (Test-Path $DumpbinPath)) {
		# 找不到工具时不能静默通过：那会让这条约束失去保护
		$failures.Add("找不到 dumpbin.exe：$DumpbinPath，无法检查 $($entry.Name) 的运行时依赖")
		continue
	}

	$out = & $DumpbinPath /nologo /dependents $dll 2>&1 | Out-String
	$imports = [regex]::Matches($out, '(?im)^\s+([A-Za-z0-9_\-\.]+\.dll)\s*$') |
		ForEach-Object { $_.Groups[1].Value } | Sort-Object -Unique

	$forbidden = $imports | Where-Object { $_ -match '^vtk' -or $_ -match '^TK' }
	if ($forbidden) {
		$failures.Add("$($entry.Name) 出现引擎运行时依赖：" + ($forbidden -join ', ') + "（$($entry.Why)）")
	}
}

# ---- 检查 2：公共头文件不出现第三方类型名 ----

# 只认类型名形态，避免把注释里的 "VTK"、"OCCT" 当成违规
$thirdPartyPattern = '\b(vtk[A-Z][A-Za-z0-9]*|TopoDS_[A-Za-z0-9_]+|TopAbs_[A-Za-z0-9_]+|TopTools_[A-Za-z0-9_]+|TopExp_[A-Za-z0-9_]+|gp_[A-Za-z0-9_]+|BRep[A-Za-z0-9_]*|NCollection_[A-Za-z0-9_]+|TCollection_[A-Za-z0-9_]+|Standard_[A-Za-z0-9_]+|QVTK[A-Za-z0-9_]+|vtkSmartPointer|Handle\s*\()'

$modules = @('Core', 'Geometry', 'Render', 'View', 'UserInterface')
foreach ($module in $modules) {
	$includeRoot = Join-Path $SourceDir "$module/include/$module"
	if (-not (Test-Path $includeRoot)) { continue }

	# detail/ 是受控泄漏点，允许出现引擎类型；只检查其余公共头
	$publicHeaders = Get-ChildItem $includeRoot -Filter '*.h' -File -ErrorAction SilentlyContinue
	foreach ($header in $publicHeaders) {
		$hits = Select-String -Path $header.FullName -Pattern $thirdPartyPattern -AllMatches
		foreach ($hit in $hits) {
			$failures.Add("$($header.Name):$($hit.LineNumber) 公共头出现第三方类型：$($hit.Line.Trim())")
		}
	}
}

# ---- 检查 3：detail 头文件只能被允许的实现文件包含 ----

$accessRules = @(
	@{ Header = 'OcctShapeAccess.h'; Allowed = @('Geometry/src/', 'Render/src/') },
	@{ Header = 'VtkRendererAccess.h'; Allowed = @('Render/src/', 'View/src/') }
)

foreach ($rule in $accessRules) {
	$needle = "detail/$($rule.Header)"
	# 检查目标：真正的实现文件。头文件的路径本身就承载受控泄漏点的语义，
	# 不参与"包含是否越界"的判定。
	$codeFiles = Get-ChildItem $SourceDir -Recurse -Include '*.cpp' -File -ErrorAction SilentlyContinue |
		Where-Object { $_.FullName -notmatch '\\(build|\.git|\.vs|tests)\\' }

	foreach ($file in $codeFiles) {
		$hits = Select-String -Path $file.FullName -Pattern ([regex]::Escape($needle)) -ErrorAction SilentlyContinue
		if (-not $hits) { continue }

		$relative = $file.FullName.Substring($SourceDir.Length).TrimStart('\', '/').Replace('\', '/')
		$allowed = $false
		foreach ($prefix in $rule.Allowed) {
			if ($relative.StartsWith($prefix, [System.StringComparison]::OrdinalIgnoreCase)) { $allowed = $true; break }
		}

		if (-not $allowed) {
			$failures.Add("$relative 包含了受控泄漏点 $needle，但不在允许范围（$($rule.Allowed -join ', ')）")
		}
	}
}

# ---- 汇总 ----

if ($failures.Count -gt 0) {
	Write-Host "架构检查失败，共 $($failures.Count) 项：" -ForegroundColor Red
	foreach ($f in $failures) { Write-Host "  [FAIL] $f" -ForegroundColor Red }
	exit 1
}

Write-Host '架构检查通过：Core 无引擎依赖、公共头无第三方类型、detail 头包含受控'
exit 0
