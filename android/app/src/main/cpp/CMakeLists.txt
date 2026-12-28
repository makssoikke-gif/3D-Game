cmake_minimum_required(VERSION 3.22.1)
project(pqg_android LANGUAGES CXX)

set(PQG_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/../../../../.. ${CMAKE_CURRENT_BINARY_DIR}/pqg-core)

add_library(pqg_android SHARED jni_bridge.cpp)
target_compile_features(pqg_android PRIVATE cxx_std_20)
target_link_libraries(pqg_android PRIVATE pqg_core android log vulkan)
