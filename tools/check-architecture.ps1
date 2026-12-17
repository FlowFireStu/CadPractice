# 架构静态检查：检查项见 docs/dev/设计.md §7。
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

$SourceDir = [System.IO.Path]::GetFullPath($SourceDir).TrimEnd('\', '/')
$BinaryDir = [System.IO.Path]::GetFullPath($BinaryDir).TrimEnd('\', '/')

# ---- 规则 ----

# 引擎类型（OCCT / VTK）。Handle 只匹配 OCCT 句柄写法 Handle(Type)，避免误伤同名函数。
$engineTypePattern = '\b(vtk[A-Z][A-Za-z0-9]*|TopoDS_[A-Za-z0-9_]+|TopAbs_[A-Za-z0-9_]+|TopTools_[A-Za-z0-9_]+|TopExp_[A-Za-z0-9_]+|gp_[A-Za-z0-9_]+|BRep[A-Za-z0-9_]*|NCollection_[A-Za-z0-9_]+|TCollection_[A-Za-z0-9_]+|Standard_[A-Za-z0-9_]+|QVTK[A-Za-z0-9_]+|vtkSmartPointer|opencascade::handle|Handle\s*\(\s*[A-Z][A-Za-z0-9_]*\s*\))'

# Qt 类型只在不认识 Qt 的模块中禁止；View 与 UserInterface 的公共头允许 Qt 类型。
$qtTypePattern = '\bQ[A-Z][A-Za-z0-9_]*\b'
$qtFreeModules = @('Core', 'Geometry', 'Render')

# 公共头：凡含 include/<模块名> 的顶层模块都自动纳入；必需模块清单防止路径失效后静默跳过。
$requiredHeaderModules = @('Core', 'Geometry', 'Render', 'View', 'UserInterface')
$headerExtensions = @('.h', '.hpp', '.inl', '.hxx')

# 运行时依赖：Core 与 UserInterface 不得含 VTK / OCCT；CadPractice.exe 允许 VTK（仅表面格式），不得含 OCCT。
$runtimeRules = @(
	@{ Name = 'Core.dll'; ForbidVtk = $true; ForbidOcct = $true },
	@{ Name = 'UserInterface.dll'; ForbidVtk = $true; ForbidOcct = $true },
	@{ Name = 'CadPractice.exe'; ForbidVtk = $false; ForbidOcct = $true }
)

# detail 访问头只允许出现在指定实现目录的源码或头文件中。
$accessRules = @(
	@{ Header = 'OcctShapeAccess.h'; Allowed = @('Geometry/src/', 'Render/src/') },
	@{ Header = 'VtkRendererAccess.h'; Allowed = @('Render/src/', 'View/src/') }
)
$codeExtensions = @('.cpp', '.h', '.hpp', '.hxx', '.inl')

# ---- 规则自检：正则失效或规则表写坏时直接失败，不静默通过 ----

function Assert-Rule([bool]$condition, [string]$what)
{
	if (-not $condition)
	{
		$failures.Add("规则自检失败：$what")
	}
}

foreach ($sample in @('vtkRenderWindow', 'vtkSmartPointer<vtkActor>', 'TopoDS_Shape', 'gp_Pnt', 'BRepPrimAPI_MakeBox', 'Handle(Geom_Shape)', 'opencascade::handle<Geom_Shape>', 'QVTKOpenGLNativeWidget'))
{
	Assert-Rule ([regex]::IsMatch($sample, $engineTypePattern)) "引擎类型模式未命中 $sample"
}
foreach ($sample in @('Render::Renderer', 'Geometry::Shape', 'std::string', 'MyHandle(x)', 'Queue'))
{
	Assert-Rule (-not [regex]::IsMatch($sample, $engineTypePattern)) "引擎类型模式误命中 $sample"
}
foreach ($sample in @('QString', 'QWidget', 'QMainWindow'))
{
	Assert-Rule ([regex]::IsMatch($sample, $qtTypePattern)) "Qt 类型模式未命中 $sample"
}
foreach ($sample in @('Core::Scene', 'Geometry::Shape', 'Q_OBJECT', 'Queue'))
{
	Assert-Rule (-not [regex]::IsMatch($sample, $qtTypePattern)) "Qt 类型模式误命中 $sample"
}

# ---- 检查 1：运行时不依赖 ----

foreach ($entry in $runtimeRules)
{
	$binary = Join-Path $BinaryDir $entry.Name
	if (-not (Test-Path $binary))
	{
		$failures.Add("找不到 $binary，无法检查 $($entry.Name) 的运行时依赖")
		continue
	}
	if (-not (Test-Path $DumpbinPath))
	{
		$failures.Add("找不到 dumpbin.exe：$DumpbinPath，无法检查 $($entry.Name) 的运行时依赖")
		continue
	}

	$out = & $DumpbinPath /nologo /dependents $binary 2>&1 | Out-String
	$imports = [regex]::Matches($out, '(?im)^\s+([A-Za-z0-9_\-\.]+\.dll)\s*$') |
		ForEach-Object { $_.Groups[1].Value } | Sort-Object -Unique

	if ($entry.ForbidOcct)
	{
		$occt = $imports | Where-Object { $_ -cmatch '^TK' }
		if ($occt)
		{
			$failures.Add("$($entry.Name) 出现 OCCT 运行时依赖：" + ($occt -join ', '))
		}
	}
	if ($entry.ForbidVtk)
	{
		$vtk = $imports | Where-Object { $_ -cmatch '^vtk' }
		if ($vtk)
		{
			$failures.Add("$($entry.Name) 出现 VTK 运行时依赖：" + ($vtk -join ', '))
		}
	}
}

# ---- 检查 2：公共头不出现第三方类型 ----

$headerRoots = @()
foreach ($dir in Get-ChildItem $SourceDir -Directory -ErrorAction SilentlyContinue)
{
	$includeRoot = Join-Path $dir.FullName "include\$($dir.Name)"
	if (Test-Path $includeRoot)
	{
		$headerRoots += [pscustomobject]@{ Module = $dir.Name; Path = $includeRoot }
	}
}

foreach ($required in $requiredHeaderModules)
{
	if (-not ($headerRoots | Where-Object { $_.Module -eq $required }))
	{
		$failures.Add("规则自检失败：未找到必需模块 $required 的公共头目录 include/$required")
	}
}

$checkedHeaders = 0
foreach ($root in $headerRoots)
{
	$headers = Get-ChildItem $root.Path -Recurse -File -ErrorAction SilentlyContinue |
		Where-Object {
			$headerExtensions -contains $_.Extension.ToLowerInvariant() -and
			$_.FullName -notmatch '\\detail(\\|$)'
		}

	$patterns = @($engineTypePattern)
	if ($qtFreeModules -contains $root.Module)
	{
		$patterns += $qtTypePattern
	}

	foreach ($header in $headers)
	{
		$checkedHeaders++
		foreach ($pattern in $patterns)
		{
			$hits = Select-String -Path $header.FullName -Pattern $pattern -AllMatches
			foreach ($hit in $hits)
			{
				$failures.Add("$($header.Name):$($hit.LineNumber) 公共头出现第三方类型：$($hit.Line.Trim())")
			}
		}
	}
}
if ($checkedHeaders -eq 0)
{
	$failures.Add('规则自检失败：未扫描到任何公共头文件')
}

# ---- 检查 3：detail 访问头只被允许的实现文件包含 ----

$sourceFiles = Get-ChildItem $SourceDir -Recurse -File -ErrorAction SilentlyContinue |
	Where-Object {
		$codeExtensions -contains $_.Extension.ToLowerInvariant() -and
		$_.FullName -notmatch '\\(build|\.git|\.vs|tests)\\'
	}

foreach ($rule in $accessRules)
{
	$accessHeader = $null
	foreach ($root in $headerRoots)
	{
		$found = Get-ChildItem $root.Path -Recurse -File -Filter $rule.Header -ErrorAction SilentlyContinue |
			Where-Object { $_.Directory.Name -eq 'detail' }
		if ($found)
		{
			$accessHeader = $found | Select-Object -First 1
			break
		}
	}
	if (-not $accessHeader)
	{
		$failures.Add("规则自检失败：找不到访问头 $($rule.Header)")
		continue
	}

	$needlePattern = '^\s*#\s*include\s*[<"][^>"]*detail/' + [regex]::Escape($rule.Header) + '[>"]'
	Assert-Rule ([regex]::IsMatch('#include "Geometry/detail/OcctShapeAccess.h"'.Replace('OcctShapeAccess.h', $rule.Header), $needlePattern)) "访问头包含模式未命中 $($rule.Header)"
	Assert-Rule (-not [regex]::IsMatch(' * @file detail/' + $rule.Header, $needlePattern)) "访问头包含模式误命中注释 $($rule.Header)"

	foreach ($file in $sourceFiles)
	{
		$hits = Select-String -Path $file.FullName -Pattern $needlePattern -ErrorAction SilentlyContinue
		if (-not $hits) { continue }

		$relative = $file.FullName.Substring($SourceDir.Length).TrimStart('\', '/').Replace('\', '/')
		$allowed = $false
		foreach ($prefix in $rule.Allowed)
		{
			if ($relative.StartsWith($prefix, [System.StringComparison]::OrdinalIgnoreCase)) { $allowed = $true; break }
		}

		if (-not $allowed)
		{
			foreach ($hit in $hits)
			{
				$failures.Add("${relative}:$($hit.LineNumber) 包含了受控泄漏点 detail/$($rule.Header)，但不在允许范围（$($rule.Allowed -join ', ')）")
			}
		}
	}
}

# ---- 汇总 ----

if ($failures.Count -gt 0)
{
	Write-Host "架构检查失败，共 $($failures.Count) 项：" -ForegroundColor Red
	foreach ($f in $failures) { Write-Host "  [FAIL] $f" -ForegroundColor Red }
	exit 1
}

Write-Host '架构检查通过：运行时依赖受控、公共头无第三方类型、detail 头包含受控'
exit 0
