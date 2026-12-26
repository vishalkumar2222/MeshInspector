# VTK rendering code; no Qt here.
add_library(MeshRendering STATIC
        include/VtkMeshAdapter.h
        src/VtkMeshAdapter.cpp
)

target_include_directories(MeshRendering PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(MeshRendering PUBLIC MeshCore ${VTK_LIBRARIES})
