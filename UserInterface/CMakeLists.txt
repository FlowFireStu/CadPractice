add_library(UserInterface SHARED
	include/UserInterface/UserInterfaceModule.h
	include/UserInterface/MainWindow.h
	src/MainWindow.cpp
	src/MainWindow.ui
)

target_include_directories(UserInterface PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_definitions(UserInterface PRIVATE CADPRACTICE_USERINTERFACE_BUILD)
target_link_libraries(UserInterface PUBLIC
	Controller
	Render
	Qt6::Widgets
	VTK::GUISupportQt
)

set_target_properties(UserInterface PROPERTIES AUTOMOC ON AUTOUIC ON)
