# 几何用到 OCCT 的 ModelingAlgorithms（基本体构造 BRepPrimAPI_*，TKPrim；
# 拓扑构造器 BRepBuilderAPI_MakeEdge/MakeFace/MakePolygon，TKTopAlgo；
# 布尔运算 BRepAlgoAPI_Fuse/Cut/Common，TKBO）
# 与 DataExchange（STEP / IGES 读取器）。
# OCCT 的组件不会自动拉入被依赖的组件，必须显式列出依赖闭包：
# DataExchange 的 TKDESTEP / TKDEIGES 在链接接口里引用了 ApplicationFramework
# 与 Visualization 的 target。组件按书写顺序 include，被依赖的必须先出现，
# 否则后者的 Targets 文件找不到它引用的 target，configure 报 imported targets missing。
find_package(OpenCASCADE REQUIRED COMPONENTS
	FoundationClasses
	ModelingData
	ModelingAlgorithms
	Visualization
	ApplicationFramework
	DataExchange
)

add_library(Geometry SHARED
	include/Geometry/Boolean.h
	include/Geometry/Direction.h
	include/Geometry/GeometryModule.h
	include/Geometry/Placement.h
	include/Geometry/Plane.h
	include/Geometry/Point.h
	include/Geometry/PrimitiveFactory.h
	include/Geometry/Shape.h
	include/Geometry/ShapeReader.h
	include/Geometry/Transform.h
	include/Geometry/Vector.h
	include/Geometry/detail/OcctShapeAccess.h
	src/Boolean.cpp
	src/Direction.cpp
	src/Placement.cpp
	src/Plane.cpp
	src/PrimitiveFactory.cpp
	src/Shape.cpp
	src/ShapeDecomposition.cpp
	src/ShapeDecomposition.h
	src/ShapeReader.cpp
	src/Transform.cpp
	src/Vector.cpp
)

target_include_directories(Geometry PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_definitions(Geometry PRIVATE CADPRACTICE_GEOMETRY_BUILD)
target_link_libraries(Geometry PRIVATE
	TKPrim
	TKTopAlgo
	TKBO
	TKDESTEP
	TKDEIGES
	TKXSBase
)

# 向运行时聚合目标登记本模块及其第三方库，供 EXE 收集 DLL
if(COMMAND cadpractice_register_runtime)
	cadpractice_register_runtime(
		Geometry
		TKPrim
		TKTopAlgo
		TKBO
		TKDESTEP
		TKDEIGES
		TKXSBase
	)
endif()
