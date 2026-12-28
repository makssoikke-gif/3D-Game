cmake_minimum_required(VERSION 3.20)
project(PQG VERSION 0.1.0 LANGUAGES CXX)

option(PQG_BUILD_TESTS "Build PQG foundation tests" ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(pqg_core
    engine/core/src/seed.cpp
    engine/voxel/src/voxel_brick.cpp
    engine/voxel/src/sparse_voxel_world.cpp
    engine/sdf/src/distance_field.cpp
    engine/generation/src/terrain_generator.cpp
    engine/vegetation/src/voxel_bonds.cpp
    engine/world/src/save_codec.cpp
)

target_include_directories(pqg_core PUBLIC
    engine/core/include
    engine/materials/include
    engine/voxel/include
    engine/world/include
    engine/sdf/include
    engine/generation/include
    engine/vegetation/include
    engine/physics/include
)

if(MSVC)
    target_compile_options(pqg_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(pqg_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
endif()

if(PQG_BUILD_TESTS)
    enable_testing()
    add_executable(pqg_foundation_tests tests/foundation_tests.cpp)
    target_link_libraries(pqg_foundation_tests PRIVATE pqg_core)
    add_test(NAME pqg_foundation_tests COMMAND pqg_foundation_tests)
endif()
