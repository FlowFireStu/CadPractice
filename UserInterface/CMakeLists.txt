find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(VTK REQUIRED COMPONENTS GUISupportQt InteractionStyle)

add_library(UserInterface SHARED
	include/UserInterface/UserInterfaceModule.h
	include/UserInterface/MainWindow.h
	src/MainWindow.cpp
	src/MainWindow.ui
	src/SignalBridge.cpp
	src/SignalBridge.h
)

target_include_directories(UserInterface PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_definitions(UserInterface PRIVATE CADPRACTICE_USERINTERFACE_BUILD)
target_link_libraries(UserInterface PRIVATE
	Core
	Render
	Qt6::Widgets
	VTK::GUISupportQt
	VTK::InteractionStyle
)

# 向运行时聚合目标登记本模块及其第三方库，供 EXE 收集 DLL
target_link_libraries(CadPracticeRuntime INTERFACE
	UserInterface
	Qt6::Widgets
	VTK::GUISupportQt
	VTK::InteractionStyle
)

set_target_properties(UserInterface PROPERTIES AUTOMOC ON AUTOUIC ON)
