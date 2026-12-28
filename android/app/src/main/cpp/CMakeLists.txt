cmake_minimum_required(VERSION 3.22.1)
project(pqg_android LANGUAGES CXX)

set(PQG_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/../../../../.. ${CMAKE_CURRENT_BINARY_DIR}/pqg-core)

find_program(GLSLANG_VALIDATOR glslangValidator REQUIRED)
find_package(Python3 COMPONENTS Interpreter REQUIRED)
set(PQG_SHADER_DIR ${CMAKE_CURRENT_LIST_DIR}/../../shaders)
set(PQG_GENERATED_DIR ${CMAKE_CURRENT_BINARY_DIR}/generated)
set(PQG_SHADER_HEADER ${PQG_GENERATED_DIR}/pqg_shaders.hpp)
add_custom_command(
    OUTPUT ${PQG_SHADER_HEADER}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${PQG_GENERATED_DIR}
    COMMAND ${Python3_EXECUTABLE} ${PQG_SHADER_DIR}/embed_shaders.py
            ${PQG_SHADER_DIR} ${PQG_SHADER_HEADER} ${GLSLANG_VALIDATOR}
    DEPENDS
        ${PQG_SHADER_DIR}/scene.vert
        ${PQG_SHADER_DIR}/scene.frag
        ${PQG_SHADER_DIR}/embed_shaders.py
    VERBATIM
)
add_custom_target(pqg_shaders DEPENDS ${PQG_SHADER_HEADER})

add_library(pqg_android SHARED jni_bridge.cpp ${PQG_SHADER_HEADER})
add_dependencies(pqg_android pqg_shaders)
target_include_directories(pqg_android PRIVATE ${PQG_GENERATED_DIR})
target_compile_features(pqg_android PRIVATE cxx_std_20)
target_compile_options(pqg_android PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(pqg_android PRIVATE pqg_core android log vulkan)
