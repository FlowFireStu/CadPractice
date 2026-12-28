add_library(Core SHARED
	include/Core/AppController.h
	include/Core/AppSignals.h
	include/Core/CoreModule.h
	include/Core/Editor.h
	include/Core/EntityId.h
	include/Core/EntitySummary.h
	include/Core/GeometryData.h
	include/Core/SceneEditor.h
	include/Core/SelectionMode.h
	include/Core/Signal.h
	src/AppController.cpp
	src/Command/Command.h
	src/Command/Commands.h
	src/Command/CommandStack.cpp
	src/Command/CommandStack.h
	src/Command/Commands.cpp
	src/Editor/Editor.cpp
	src/Editor/SceneEditor.cpp
	src/Entity.cpp
	src/Entity.h
	src/Scene.cpp
	src/Scene.h
	src/Signal.cpp
)

target_include_directories(Core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_include_directories(Core PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_definitions(Core PRIVATE CADPRACTICE_CORE_BUILD)
target_link_libraries(Core PRIVATE
	Geometry
	Render
)

# 向运行时聚合目标登记本模块（无第三方依赖），供 EXE 收集 DLL
if(COMMAND cadpractice_register_runtime)
	cadpractice_register_runtime(Core)
endif()
