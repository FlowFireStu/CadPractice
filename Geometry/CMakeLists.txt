add_library(Geometry SHARED
	include/Geometry/GeometryModule.h
	include/Geometry/OcctShapeAccess.h
	include/Geometry/Shape.h
	include/Geometry/ShapeFactory.h
	src/Shape.cpp
	src/ShapeFactory.cpp
)

target_include_directories(Geometry PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_definitions(Geometry PRIVATE CADPRACTICE_GEOMETRY_BUILD)
target_link_libraries(Geometry PUBLIC TKPrim)
