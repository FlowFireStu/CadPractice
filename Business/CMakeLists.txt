add_library(Business SHARED
	include/Business/BusinessModule.h
	include/Business/Scene.h
	src/Scene.cpp
)

target_include_directories(Business PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_definitions(Business PRIVATE CADPRACTICE_BUSINESS_BUILD)
target_link_libraries(Business PUBLIC
	Geometry
	Render
	VTK::RenderingCore
)
