add_library(Controller SHARED
	include/Controller/ControllerModule.h
	include/Controller/AppController.h
	src/AppController.cpp
)

target_include_directories(Controller PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_definitions(Controller PRIVATE CADPRACTICE_CONTROLLER_BUILD)
target_link_libraries(Controller PUBLIC
	Business
	Render
)
