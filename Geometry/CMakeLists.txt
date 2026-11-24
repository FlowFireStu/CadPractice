# 几何只用到 OCCT 的 ModelingAlgorithms 模块：基本体构造（BRepPrimAPI_*，TKPrim）
# 与拓扑构造器（BRepBuilderAPI_MakeEdge/MakeFace/MakePolygon，TKTopAlgo）。
# OCCT 的组件不会自动拉入被依赖的组件，必须显式列出依赖闭包。
find_package(OpenCASCADE REQUIRED COMPONENTS
	FoundationClasses
	ModelingData
	ModelingAlgorithms
)

add_library(Geometry SHARED
	include/Geometry/Direction.h
	include/Geometry/GeometryModule.h
	include/Geometry/Placement.h
	include/Geometry/Point.h
	include/Geometry/PrimitiveFactory.h
	include/Geometry/Shape.h
	include/Geometry/Vector.h
	include/Geometry/detail/OcctShapeAccess.h
	src/Direction.cpp
	src/Placement.cpp
	src/PrimitiveFactory.cpp
	src/Shape.cpp
	src/Vector.cpp
)

target_include_directories(Geometry PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_definitions(Geometry PRIVATE CADPRACTICE_GEOMETRY_BUILD)
target_link_libraries(Geometry PRIVATE
	TKPrim
	TKTopAlgo
)

# 向运行时聚合目标登记本模块及其第三方库，供 EXE 收集 DLL
target_link_libraries(CadPracticeRuntime INTERFACE
	Geometry
	TKPrim
	TKTopAlgo
)
