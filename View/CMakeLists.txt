find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(VTK REQUIRED COMPONENTS GUISupportQt InteractionStyle)

add_library(View SHARED
	include/View/ViewModule.h
	include/View/RenderView.h
	src/RenderView.cpp
	src/SelectionStyle.cpp
	src/SelectionStyle.h
)

target_include_directories(View PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_definitions(View PRIVATE CADPRACTICE_VIEW_BUILD)
target_link_libraries(View PRIVATE
	Render
	Qt6::Widgets
	VTK::GUISupportQt
	VTK::InteractionStyle
)

# 向运行时聚合目标登记本模块及其第三方库，供 EXE 收集 DLL
if(COMMAND cadpractice_register_runtime)
	cadpractice_register_runtime(
		View
		Qt6::Widgets
		VTK::GUISupportQt
		VTK::InteractionStyle
	)
endif()

# 本模块有 Q_OBJECT 与虚函数重写
set_target_properties(View PROPERTIES AUTOMOC ON)
