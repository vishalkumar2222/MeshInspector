# ─── Library ──────────────────────────────────────────────────────────────────

add_executable(MeshInspectorApp main.cpp)

target_link_libraries(MeshInspectorApp
        PUBLIC
        MeshCore MeshAnalysis IO VtkAdapter)

target_compile_options(MeshInspectorApp PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
        $<$<CXX_COMPILER_ID:MSVC>:/W4>
)