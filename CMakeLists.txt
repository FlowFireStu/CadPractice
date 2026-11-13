cmake_minimum_required(VERSION 3.23)

project(CadPractice LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 所有产物统一输出到 build/bin/<CONFIG>
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>")

if (MSVC)
    add_compile_options(/W4 /utf-8)
endif ()

find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(VTK REQUIRED COMPONENTS GUISupportQt RenderingCore RenderingOpenGL2 InteractionStyle)
find_package(OpenCASCADE REQUIRED)

add_subdirectory(Geometry)
add_subdirectory(Render)
add_subdirectory(Business)
add_subdirectory(Controller)
add_subdirectory(UserInterface)
add_subdirectory(CadPractice)
