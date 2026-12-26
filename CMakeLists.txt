cmake_minimum_required(VERSION 3.21)
project(MeshInspector VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(MESHINSPECTOR_BUILD_GUI "Build the Qt/VTK application" ON)
option(MESHINSPECTOR_BUILD_EXAMPLES "Build the console examples" ON)
option(MESHINSPECTOR_BUILD_TESTS "Build the unit tests" ON)

# Keep every executable and its DLLs in one folder.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

if (MESHINSPECTOR_BUILD_GUI)
    include(cmake/Dependencies.cmake)
endif ()

add_subdirectory(src)

if (MESHINSPECTOR_BUILD_GUI)
    add_subdirectory(apps)
endif ()

if (MESHINSPECTOR_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif ()

if (MESHINSPECTOR_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif ()
