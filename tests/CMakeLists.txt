# 测试组织与运行方式见 docs/dev/开发.md §8.1。
if (POLICY CMP0135)
	cmake_policy(SET CMP0135 NEW)
endif ()

include(FetchContent)

set(DOCTEST_WITH_MAIN_IN_STATIC_LIB OFF CACHE BOOL "doctest 自带 main 静态库" FORCE)
set(DOCTEST_NO_INSTALL ON CACHE BOOL "跳过 doctest 安装规则" FORCE)

FetchContent_Declare(
	doctest
	URL https://github.com/doctest/doctest/releases/download/v2.5.3/doctest-v2.5.3.tar.gz
	URL_HASH SHA256=eb4a39729d091e43d4d593888bf4d145ee9a0f0e13f7404484b6f2fb60d5d50f
)
FetchContent_MakeAvailable(doctest)
include(${DOCTEST_CMAKE_HELPER})

add_library(DoctestMain OBJECT doctest_main.cpp)
target_link_libraries(DoctestMain PRIVATE doctest::doctest)

function(cadpractice_deploy_test_dlls target)
	add_custom_command(TARGET ${target} POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy_if_different
			$<TARGET_RUNTIME_DLLS:${target}>
			$<TARGET_FILE_DIR:${target}>
		COMMAND_EXPAND_LISTS
	)
endfunction()

function(cadpractice_add_doctest_test target)
	add_executable(${target} ${ARGN})
	target_link_libraries(${target} PRIVATE DoctestMain doctest::doctest)
	cadpractice_deploy_test_dlls(${target})
	doctest_discover_tests(${target} PROPERTIES TIMEOUT 60 LABELS unit)
endfunction()

find_package(OpenCASCADE REQUIRED COMPONENTS
	FoundationClasses
	ModelingData
	ModelingAlgorithms
	Visualization
	ApplicationFramework
	DataExchange
)

cadpractice_add_doctest_test(GeometryTests
	Geometry/GeometryTests.cpp
)
target_link_libraries(GeometryTests PRIVATE Geometry)
target_link_libraries(GeometryTests PRIVATE TKTopAlgo TKMath TKBRep)

cadpractice_add_doctest_test(SceneTests
	Core/SceneTests.cpp
)
target_link_libraries(SceneTests PRIVATE Core Geometry Render)
target_include_directories(SceneTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../Core/src)

cadpractice_add_doctest_test(FileIOTests
	Integration/FileIOTests.cpp
)
target_link_libraries(FileIOTests PRIVATE Core Geometry Render TKDESTEP TKXSBase)
target_include_directories(FileIOTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../Core/src)

get_filename_component(MSVC_TOOL_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
set(DUMPBIN_PATH "${MSVC_TOOL_BIN_DIR}/dumpbin.exe")

add_test(
	NAME ArchitectureChecks
	COMMAND pwsh -NoProfile -ExecutionPolicy Bypass
		-File "${CMAKE_CURRENT_SOURCE_DIR}/../tools/check-architecture.ps1"
		-SourceDir "${CMAKE_CURRENT_SOURCE_DIR}/.."
		-BinaryDir "$<TARGET_FILE_DIR:Core>"
		-DumpbinPath "${DUMPBIN_PATH}"
)

set_tests_properties(ArchitectureChecks PROPERTIES DEPENDS SceneTests)
