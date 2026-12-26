# WIN32: no console window next to the application.
add_executable(MeshInspector WIN32 main.cpp)
target_link_libraries(MeshInspector PRIVATE MeshUi)

# Registers VTK's OpenGL and interaction factories.
vtk_module_autoinit(TARGETS MeshInspector MODULES ${VTK_LIBRARIES})

if (WIN32)
    # --svg: the icons need Qt's SVG plugins, which windeployqt cannot detect.
    # Copy the VTK and Qt DLLs next to the executable so it runs directly.
    get_target_property(_qmake Qt6::qmake IMPORTED_LOCATION)
    get_filename_component(_qt_bin "${_qmake}" DIRECTORY)
    add_custom_command(TARGET MeshInspector POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_RUNTIME_DLLS:MeshInspector> $<TARGET_FILE_DIR:MeshInspector>
            COMMAND "${_qt_bin}/windeployqt.exe" --svg --no-translations --no-compiler-runtime --verbose 0
            $<TARGET_FILE:MeshInspector>
            COMMAND_EXPAND_LISTS
            VERBATIM
    )
endif ()
