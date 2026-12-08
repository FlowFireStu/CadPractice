# 本文件用到 Qt6::windeployqt；其余 Qt/VTK 依赖经 CadPracticeRuntime 传递得到
find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(CadPractice WIN32
	src/main.cpp
)

# 只链聚合目标：既拿到各模块的头文件与库，又让 $<TARGET_RUNTIME_DLLS> 能收集到全部运行时 DLL
target_link_libraries(CadPractice PRIVATE CadPracticeRuntime)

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

# 生成测试用的几何样例到 samples/ 子目录，供人工验收「文件 → 打开…」。
# 生成器是独立目标，失败不应阻断主程序构建。
# 必须先建目录：生成器只写文件，不会创建目录，目录不存在时所有写入都会静默失败。
if (TARGET MakeSamples)
	add_custom_command(TARGET CadPractice POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:CadPractice>/samples"
		COMMAND MakeSamples "$<TARGET_FILE_DIR:CadPractice>/samples"
		COMMENT "生成几何样例文件"
	)
endif ()
