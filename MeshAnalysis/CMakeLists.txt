file(GLOB_RECURSE SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
file(GLOB_RECURSE HEADERS ${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp)

# ─── Library ──────────────────────────────────────────────────────────────────

add_library(MeshAnalysis
        ${SOURCES}
        ${HEADERS}
)

target_link_libraries(MeshAnalysis
        PUBLIC
        MeshCore)

target_include_directories(MeshAnalysis
        PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_compile_options(MeshAnalysis PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
        $<$<CXX_COMPILER_ID:MSVC>:/W4>
)
