# 测试与架构静态检查
#
# 三条检查都是"必须长期维持的约束"的机器判定，见 docs/dev/设计.md §7。
# 启用方式（根 CMakeLists.txt 末尾）：
#   include(CTest)
#   if (BUILD_TESTING)
#       add_subdirectory(tests)
#   endif ()
#
# 说明：测试可执行文件直接链接各模块，不经 CadPracticeRuntime 聚合目标。
# 原因是聚合目标带有全部第三方的头文件路径，链接它意味着测试也能随手包含
# 引擎头文件——那正是分层要禁止的事。
#
# 运行时 DLL 由测试目标自行收集，不借 CadPractice 部署动作的副作用：
# 单独构建测试目标时也应当可直接运行。

add_executable(SceneInvariants
	SceneInvariants.cpp
)

# 写读闭环测试用引擎的 STEP 写入器造素材，因此测试本身也要能看见引擎头文件。
# 这不削弱分层：tests 不在分层的模块序列里，且它直接链接各模块、不经聚合目标。
find_package(OpenCASCADE REQUIRED COMPONENTS
	FoundationClasses
	ModelingData
	ModelingAlgorithms
	Visualization
	ApplicationFramework
	DataExchange
)

target_link_libraries(SceneInvariants PRIVATE
	Core
	Geometry
	Render
	TKDESTEP
	TKXSBase
)

# 自行收集运行时依赖，不依赖 CadPractice 的 POST_BUILD 部署。
add_custom_command(TARGET SceneInvariants POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_if_different
		$<TARGET_RUNTIME_DLLS:SceneInvariants>
		$<TARGET_FILE_DIR:SceneInvariants>
	COMMAND_EXPAND_LISTS
)

add_test(NAME SceneInvariants COMMAND SceneInvariants)

# dumpbin 与 cl.exe 同目录，从编译器路径推导，不硬编码任何机器上的安装位置。
get_filename_component(MSVC_TOOL_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
set(DUMPBIN_PATH "${MSVC_TOOL_BIN_DIR}/dumpbin.exe")

# 用到 Core.dll 的实际输出目录，因此必须等构建完成后再跑
add_test(
	NAME ArchitectureChecks
	COMMAND pwsh -NoProfile -ExecutionPolicy Bypass
		-File "${CMAKE_CURRENT_SOURCE_DIR}/../tools/check-architecture.ps1"
		-SourceDir "${CMAKE_CURRENT_SOURCE_DIR}/.."
		-BinaryDir "$<TARGET_FILE_DIR:Core>"
		-DumpbinPath "${DUMPBIN_PATH}"
)

set_tests_properties(ArchitectureChecks PROPERTIES DEPENDS SceneInvariants)
