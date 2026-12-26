# Header-only until the importers are implemented.
add_library(MeshIo INTERFACE
        include/StlImporter.h
        include/NastranImporter.h
)

target_include_directories(MeshIo INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(MeshIo INTERFACE MeshCore)
