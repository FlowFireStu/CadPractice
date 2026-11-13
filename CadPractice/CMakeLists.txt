add_executable(CadPractice WIN32
	src/main.cpp
)

target_link_libraries(CadPractice PRIVATE
	Controller
	UserInterface
	Qt6::Widgets
	VTK::GUISupportQt
)

# 拷贝运行时依赖到输出目录
add_custom_command(TARGET CadPractice POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:CadPractice> $<TARGET_FILE_DIR:CadPractice>
	COMMAND_EXPAND_LISTS
)

# OCCT 的 TKService 依赖 freetype.dll，TARGET_RUNTIME_DLLS 取不到它
add_custom_command(TARGET CadPractice POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_if_different "${FREETYPE_DIR}/freetype.dll" $<TARGET_FILE_DIR:CadPractice>
)

add_custom_command(TARGET CadPractice POST_BUILD
	COMMAND Qt6::windeployqt --no-translations --no-system-d3d-compiler --no-opengl-sw $<TARGET_FILE:CadPractice>
)
