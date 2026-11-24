find_package(VTK REQUIRED COMPONENTS RenderingCore RenderingOpenGL2 InteractionStyle)
# TKIVtk 属于 OCCT 的 Visualization 模块，其 link interface 引用了 VTK 的 target。
# OCCT 组件不会自动拉入被依赖的组件，必须显式列出依赖闭包。
find_package(OpenCASCADE REQUIRED COMPONENTS
	FoundationClasses
	ModelingData
	ModelingAlgorithms
	Visualization
)

add_library(Render SHARED
	include/Render/RenderModule.h
	include/Render/RenderHandle.h
	include/Render/Renderer.h
	include/Render/detail/VtkRendererAccess.h
	src/Renderer.cpp
)

target_include_directories(Render PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_definitions(Render PRIVATE CADPRACTICE_RENDER_BUILD)
target_link_libraries(Render PRIVATE
	VTK::RenderingCore
	VTK::RenderingOpenGL2
	VTK::InteractionStyle
	TKIVtk
	Geometry
)

# 向运行时聚合目标登记本模块及其第三方库，供 EXE 收集 DLL
target_link_libraries(CadPracticeRuntime INTERFACE
	Render
	VTK::RenderingCore
	VTK::RenderingOpenGL2
	VTK::InteractionStyle
	TKIVtk
)
