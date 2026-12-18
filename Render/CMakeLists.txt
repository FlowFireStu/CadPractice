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
	include/Render/HighlightLevel.h
	include/Render/PickMode.h
	include/Render/RenderHandle.h
	include/Render/RenderTarget.h
	include/Render/Renderer.h
	include/Render/SubShapeId.h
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
if(COMMAND cadpractice_register_runtime)
	cadpractice_register_runtime(
		Render
		VTK::RenderingCore
		VTK::RenderingOpenGL2
		VTK::InteractionStyle
		TKIVtk
	)
endif()

# TKService 静态导入 freetype.dll，但它没有导入库，TARGET_RUNTIME_DLLS 收集不到，只能显式拷贝。
# 路径从 OCCT 安装位置推导；Debug 版在 bind/，其余配置在 bin/。
set(CADPRACTICE_FREETYPE_DLL
	"$<IF:$<CONFIG:Debug>,${OpenCASCADE_INSTALL_PREFIX}/win64/vc14/bind,${OpenCASCADE_INSTALL_PREFIX}/win64/vc14/bin>/freetype.dll")

add_custom_command(TARGET Render POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_if_different
		"${CADPRACTICE_FREETYPE_DLL}" "$<TARGET_FILE_DIR:Render>"
)
