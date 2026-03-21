cmake_minimum_required(VERSION 3.14)
project(MeshInspector VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(MeshAdapters)
add_subdirectory(apps)
add_subdirectory(MeshCore)
add_subdirectory(MeshAnalysis)