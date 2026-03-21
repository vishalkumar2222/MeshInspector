# ─── Library ──────────────────────────────────────────────────────────────────

add_library(IO
        StlImporter.h
        NastranImporter.h
)

target_link_libraries(IO
        PUBLIC
        MeshCore MeshAnalysis)

target_compile_options(IO PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
        $<$<CXX_COMPILER_ID:MSVC>:/W4>
)