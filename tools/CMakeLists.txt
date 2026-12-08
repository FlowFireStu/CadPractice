# 几何样例生成器，供人工验收「文件 → 打开…」使用。
#
# 不参与产品构建与 ctest。开关 CADPRACTICE_BUILD_SAMPLES 定义在根 CMakeLists.txt。

if (NOT CADPRACTICE_BUILD_SAMPLES)
    return()
endif ()

# 与 Geometry 用同一套组件闭包；OCCT 组件按书写顺序 include，被依赖的必须先出现。
find_package(OpenCASCADE REQUIRED COMPONENTS
    FoundationClasses
    ModelingData
    ModelingAlgorithms
    Visualization
    ApplicationFramework
    DataExchange
)

add_executable(MakeSamples MakeSamples.cpp)

target_link_libraries(MakeSamples PRIVATE
    TKDESTEP
    TKDEIGES
    TKXSBase
    TKPrim
    TKTopAlgo
    TKBO
)
