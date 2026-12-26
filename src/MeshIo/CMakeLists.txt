add_library(MeshIo STATIC
        include/MeshImport.h
        include/NastranImporter.h
        include/StlImporter.h
        src/ImportSupport.h
        src/MeshImport.cpp
        src/NastranImporter.cpp
        src/StlImporter.cpp
)

target_include_directories(MeshIo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(MeshIo PUBLIC MeshCore)
