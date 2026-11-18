add_library(Render SHARED
	include/Render/RenderModule.h
	include/Render/Renderer.h
	include/Render/VtkRendererAccess.h
	src/Renderer.cpp
)

target_include_directories(Render PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_definitions(Render PRIVATE CADPRACTICE_RENDER_BUILD)
target_link_libraries(Render PUBLIC
	VTK::RenderingCore
	VTK::RenderingOpenGL2
	VTK::InteractionStyle
	TKIVtk
	Geometry
)
