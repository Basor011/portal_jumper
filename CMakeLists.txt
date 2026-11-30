cmake_minimum_required(VERSION 3.16)
project(RGVezbe5MiniIgra LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
add_subdirectory(external/glfw)
add_library(glad STATIC external/glad/src/gl.c)
target_include_directories(glad PUBLIC external/glad/include)
add_executable(portal_jumper src/main.cpp src/update.cpp src/rendering.cpp src/stb.cpp)
target_include_directories(portal_jumper PRIVATE src external/stb)
target_link_libraries(portal_jumper PRIVATE glfw glad ${CMAKE_DL_LIBS})
target_compile_definitions(portal_jumper PRIVATE
    RG_SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/shaders"
    RG_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
    RG_OUTPUT_DIR="${CMAKE_CURRENT_SOURCE_DIR}/izlaz")
