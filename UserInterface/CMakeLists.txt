find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_library(UserInterface SHARED
	include/UserInterface/UserInterfaceModule.h
	include/UserInterface/MainWindow.h
	src/MainWindow/MainWindow.cpp
	src/MainWindow/MainWindow.ui
	src/PrimitiveDialogs/ParameterDialog.cpp
	src/PrimitiveDialogs/ParameterDialog.h
	src/PrimitiveDialogs/PrimitiveDialogs.cpp
	src/PrimitiveDialogs/PrimitiveDialogs.h
	src/Helpers/ParameterFields.cpp
	src/Helpers/ParameterFields.h
	src/Helpers/SignalBridge.cpp
	src/Helpers/SignalBridge.h
	src/ToolWindows/ToolPanel.cpp
	src/ToolWindows/ToolPanel.h
	src/ToolWindows/ToolWindow.cpp
	src/ToolWindows/ToolWindow.h
	src/ToolWindows/Boolean/BooleanPanel.cpp
	src/ToolWindows/Boolean/BooleanPanel.h
	src/ToolWindows/Boolean/BooleanPanel.ui
	src/ToolWindows/Boolean/CommonPanel.cpp
	src/ToolWindows/Boolean/CommonPanel.h
	src/ToolWindows/Boolean/CutPanel.cpp
	src/ToolWindows/Boolean/CutPanel.h
	src/ToolWindows/Boolean/UnionPanel.cpp
	src/ToolWindows/Boolean/UnionPanel.h
	src/ToolWindows/Transform/TransformPanel.cpp
	src/ToolWindows/Transform/TransformPanel.h
	src/ToolWindows/Transform/TransformPanel.ui
	src/ToolWindows/Transform/TranslatePanel.cpp
	src/ToolWindows/Transform/TranslatePanel.h
	src/ToolWindows/Transform/RotatePanel.cpp
	src/ToolWindows/Transform/RotatePanel.h
	src/ToolWindows/Transform/MirrorPanel.cpp
	src/ToolWindows/Transform/MirrorPanel.h
 )

target_include_directories(UserInterface PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_include_directories(UserInterface PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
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
