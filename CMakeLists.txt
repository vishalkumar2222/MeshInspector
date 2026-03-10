cmake_minimum_required(VERSION 3.14)
project(MeshInspector VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ─── Library ──────────────────────────────────────────────────────────────────

add_library(meshinspector
    src/mesh.cpp
)

target_include_directories(meshinspector
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_compile_options(meshinspector PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
)

# ─── Tests ────────────────────────────────────────────────────────────────────

option(MESHINSPECTOR_BUILD_TESTS "Build unit tests" ON)

if(MESHINSPECTOR_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
