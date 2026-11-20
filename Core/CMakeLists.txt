add_library(Core SHARED
	include/Core/CoreModule.h
	include/Core/AppController.h
	include/Core/EntityId.h
	include/Core/Scene.h
	src/AppController.cpp
	src/Scene.cpp
)

target_include_directories(Core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_definitions(Core PRIVATE CADPRACTICE_CORE_BUILD)
target_link_libraries(Core PRIVATE
	Geometry
	Render
)

# 向运行时聚合目标登记本模块（无第三方依赖），供 EXE 收集 DLL
target_link_libraries(CadPracticeRuntime INTERFACE Core)
