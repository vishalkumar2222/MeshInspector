add_subdirectory(MeshCore)
add_subdirectory(MeshAnalysis)
add_subdirectory(MeshIo)

if (MESHINSPECTOR_BUILD_GUI)
    add_subdirectory(MeshRendering)
    add_subdirectory(MeshUi)
endif ()
