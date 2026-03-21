# ─── Library ──────────────────────────────────────────────────────────────────

add_library(VtkAdapter
        VtkMeshAdapter.h
)

target_link_libraries(VtkAdapter
        PUBLIC
        MeshCore MeshAnalysis)

target_compile_options(VtkAdapter PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
        $<$<CXX_COMPILER_ID:MSVC>:/W4>
)