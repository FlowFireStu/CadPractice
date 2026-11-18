add_library(Core SHARED
	include/Core/CoreModule.h
	include/Core/AppController.h
	include/Core/Scene.h
	src/AppController.cpp
	src/Scene.cpp
)

target_include_directories(Core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_definitions(Core PRIVATE CADPRACTICE_CORE_BUILD)
target_link_libraries(Core PUBLIC
	Geometry
	Render
)
