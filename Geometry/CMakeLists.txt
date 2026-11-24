# 几何只用到图元构造（BRepPrimAPI_*），属于 OCCT 的 ModelingAlgorithms 模块。
# OCCT 的组件不会自动拉入被依赖的组件，必须显式列出依赖闭包。
find_package(OpenCASCADE REQUIRED COMPONENTS
	FoundationClasses
	ModelingData
	ModelingAlgorithms
)

add_library(Geometry SHARED
	include/Geometry/GeometryModule.h
	include/Geometry/detail/OcctShapeAccess.h
	include/Geometry/Point.h
	include/Geometry/Shape.h
	include/Geometry/ShapeFactory.h
	src/Shape.cpp
	src/ShapeFactory.cpp
)

target_include_directories(Geometry PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_definitions(Geometry PRIVATE CADPRACTICE_GEOMETRY_BUILD)
target_link_libraries(Geometry PRIVATE TKPrim)

# 向运行时聚合目标登记本模块及其第三方库，供 EXE 收集 DLL
target_link_libraries(CadPracticeRuntime INTERFACE Geometry TKPrim)
