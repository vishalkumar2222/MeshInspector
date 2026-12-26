# VTK rendering code; no Qt here. Header-only until the first .cpp is added.
add_library(MeshRendering INTERFACE
        include/VtkMeshAdapter.h
)

target_include_directories(MeshRendering INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(MeshRendering INTERFACE MeshCore ${VTK_LIBRARIES})
