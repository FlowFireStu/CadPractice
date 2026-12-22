find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_library(UserInterface SHARED
	include/UserInterface/UserInterfaceModule.h
	include/UserInterface/MainWindow.h
	src/MainWindow.cpp
	src/MainWindow.ui
	src/ParameterDialog.cpp
	src/ParameterDialog.h
	src/PrimitiveDialogs.cpp
	src/PrimitiveDialogs.h
	src/SignalBridge.cpp
	src/SignalBridge.h
	src/TransformDialog.cpp
	src/TransformDialog.h
)

target_include_directories(UserInterface PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_definitions(UserInterface PRIVATE CADPRACTICE_USERINTERFACE_BUILD)
# 只链接 View：Render::Renderer 的类型经 View 的公共头前置声明即可传递，
# 引擎接线全在 View 里，因此本模块不查找、不链接、也不包含任何引擎头文件。
target_link_libraries(UserInterface PRIVATE
	Core
	View
	Qt6::Widgets
)

# 向运行时聚合目标登记本模块及其第三方库，供 EXE 收集 DLL
if(COMMAND cadpractice_register_runtime)
	cadpractice_register_runtime(
		UserInterface
		Qt6::Widgets
	)
endif()

set_target_properties(UserInterface PROPERTIES AUTOMOC ON AUTOUIC ON)
