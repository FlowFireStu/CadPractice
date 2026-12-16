cmake_minimum_required(VERSION 3.23)

project(CadPractice LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 所有产物统一输出到 build/bin/<CONFIG>
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>")

if (MSVC)
    add_compile_options(/W4 /utf-8)
endif ()

# 运行时依赖聚合目标及其登记函数：仅供可执行文件收集 DLL，不参与编译期分层。
# 各模块通过 cadpractice_register_runtime(<模块目标> [第三方库...]) 登记自身及第三方库。
add_library(CadPracticeRuntime INTERFACE)

function(cadpractice_register_runtime module)
    target_link_libraries(CadPracticeRuntime INTERFACE ${module} ${ARGN})
endfunction()

add_subdirectory(Geometry)
add_subdirectory(Render)
add_subdirectory(Core)
add_subdirectory(View)
add_subdirectory(UserInterface)

# 几何样例生成器：产出 samples/ 供人工验收「文件 → 打开…」。
# 在 CadPractice 之前加入，后者要在自己的 POST_BUILD 里调用它。
option(CADPRACTICE_BUILD_SAMPLES "构建几何样例生成器" ON)

add_subdirectory(tools)
add_subdirectory(CadPractice)

# 测试与架构静态检查。
include(CTest)

if (BUILD_TESTING)
    add_subdirectory(tests)
endif ()
