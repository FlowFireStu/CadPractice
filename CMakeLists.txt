cmake_minimum_required(VERSION 3.23)

project(CadPractice LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 所有产物统一输出到 build/bin/<CONFIG>
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>")

if (MSVC)
    add_compile_options(/W4 /utf-8)
endif ()

# 第三方依赖由各模块在自己的 CMakeLists.txt 中 find_package，本文件只做编排。

# 运行时依赖聚合目标：仅供可执行文件收集 DLL，不参与编译期分层。
#
# 各模块已把依赖改为 PRIVATE，第三方库不再沿 link interface 传递到 EXE，
# 因此由各模块在自己的 CMakeLists.txt 里向本目标登记"自己 + 自己的第三方库"。
# 这样新增依赖时只需改动该模块一处，不必回到本文件补清单。
add_library(CadPracticeRuntime INTERFACE)

add_subdirectory(Geometry)
add_subdirectory(Render)
add_subdirectory(Core)
add_subdirectory(View)
add_subdirectory(UserInterface)

# 几何样例生成器：产出 samples/ 供人工验收「文件 → 打开…」。
# 必须在 CadPractice 之前定义，后者要在自己的 POST_BUILD 里调用它。
# 不参与产品与 ctest，可用 -DCADPRACTICE_BUILD_SAMPLES=OFF 关闭。
option(CADPRACTICE_BUILD_SAMPLES "构建几何样例生成器" ON)

if (CADPRACTICE_BUILD_SAMPLES)
    # 与 Geometry 用同一套组件闭包；OCCT 组件按书写顺序 include，被依赖的必须先出现。
    find_package(OpenCASCADE REQUIRED COMPONENTS
        FoundationClasses
        ModelingData
        ModelingAlgorithms
        Visualization
        ApplicationFramework
        DataExchange
    )

    add_executable(MakeSamples tools/MakeSamples.cpp)
    target_link_libraries(MakeSamples PRIVATE
        TKDESTEP
        TKDEIGES
        TKXSBase
        TKPrim
        TKTopAlgo
        TKBO
    )
endif ()

add_subdirectory(CadPractice)

# 测试与架构静态检查。约束的机器判定，见 docs/dev/设计.md §7。
include(CTest)

if (BUILD_TESTING)
    add_subdirectory(tests)
endif ()
