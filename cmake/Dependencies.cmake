# Locations come from Qt6_DIR and VTK_DIR (see CMakePresets.json).
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets OpenGLWidgets)

find_package(VTK 9.7 REQUIRED COMPONENTS
        CommonCore
        CommonDataModel
        FiltersGeometry
        GUISupportQt
        InteractionStyle
        InteractionWidgets
        RenderingAnnotation
        RenderingCore
        RenderingOpenGL2
)

# With MSVC, a Debug build cannot use a Release-only VTK: it would mix two C++
# runtimes and load both the debug and release Qt DLLs into one process.
if (MSVC)
    get_target_property(_vtk_configs VTK::CommonCore IMPORTED_CONFIGURATIONS)
    if (NOT "DEBUG" IN_LIST _vtk_configs)
        if (CMAKE_CONFIGURATION_TYPES)
            set(CMAKE_CONFIGURATION_TYPES Release RelWithDebInfo CACHE STRING "" FORCE)
        elseif (CMAKE_BUILD_TYPE STREQUAL "Debug")
            message(FATAL_ERROR
                    "The VTK in ${VTK_DIR} has no Debug libraries. "
                    "Use CMAKE_BUILD_TYPE=RelWithDebInfo to debug, or install a Debug VTK.")
        endif ()
    endif ()
endif ()
