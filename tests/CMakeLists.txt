add_executable(StlImporterTests StlImporterTests.cpp)
target_link_libraries(StlImporterTests PRIVATE MeshIo MeshAnalysis)
add_test(NAME StlImporterTests COMMAND StlImporterTests)

add_executable(NastranImporterTests NastranImporterTests.cpp)
target_link_libraries(NastranImporterTests PRIVATE MeshIo)
add_test(NAME NastranImporterTests COMMAND NastranImporterTests)

add_executable(MeshFactsTests MeshFactsTests.cpp)
target_link_libraries(MeshFactsTests PRIVATE MeshAnalysis)
add_test(NAME MeshFactsTests COMMAND MeshFactsTests)

if (MESHINSPECTOR_BUILD_GUI)
    add_executable(VtkMeshAdapterTests VtkMeshAdapterTests.cpp)
    target_link_libraries(VtkMeshAdapterTests PRIVATE MeshRendering)
    # Building the app copies the VTK DLLs these tests need.
    add_dependencies(VtkMeshAdapterTests MeshInspector)
    add_test(NAME VtkMeshAdapterTests COMMAND VtkMeshAdapterTests)

    add_executable(MeshSlicerTests MeshSlicerTests.cpp)
    target_link_libraries(MeshSlicerTests PRIVATE MeshRendering)
    add_dependencies(MeshSlicerTests MeshInspector)
    add_test(NAME MeshSlicerTests COMMAND MeshSlicerTests)
endif ()
