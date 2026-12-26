add_library(MeshUi STATIC
        include/ClipPlaneControl.h
        include/ImportBar.h
        include/MainWindow.h
        include/MeshInspectorController.h
        include/MeshInspectorPanel.h
        include/MeshRenderer.h
        src/ClipPlaneControl.cpp
        src/ImportBar.cpp
        src/MainWindow.cpp
        src/MeshInspectorController.cpp
        src/MeshInspectorPanel.cpp
        src/MeshRenderer.cpp
)

set_target_properties(MeshUi PROPERTIES AUTOMOC ON)
qt_add_resources(MeshUi MeshUiResources
        PREFIX "/"
        BASE resources
        FILES
        resources/style.qss
        resources/icons/check.svg
        resources/icons/flip.svg
        resources/icons/logo.svg
        resources/icons/open.svg
)

target_include_directories(MeshUi PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(MeshUi
        PUBLIC
        MeshAnalysis
        MeshIo
        MeshRendering
        Qt6::Widgets
        Qt6::OpenGLWidgets
)

target_compile_options(MeshUi PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
        $<$<CXX_COMPILER_ID:MSVC>:/W4>
)
