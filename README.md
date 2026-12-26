# MeshInspector

A C++17 desktop application for inspecting 3D meshes, and the base for GPU-based
clipping. The UI uses Qt 6 and rendering uses VTK 9.7.

The window layout is in place, with a placeholder cube in the 3D view. The
controls are not connected to the scene: clipping, display options, view
directions and mesh import are not implemented yet.

## Project structure

```
MeshInspector/
├── CMakeLists.txt
├── CMakePresets.json        # Qt and VTK locations, generator
├── cmake/Dependencies.cmake # find_package for Qt and VTK
├── src/
│   ├── MeshCore/            # Mesh data structures (no dependencies)
│   ├── MeshAnalysis/        # Topology, quality, statistics, validation
│   ├── MeshIo/              # STL / Nastran importers (stubs)
│   ├── MeshRendering/       # VTK code, no Qt; GPU clipping belongs here
│   └── MeshUi/              # Qt widgets and main window
├── apps/MeshInspector/      # The application
└── examples/AnalysisDemo/   # Console demo of MeshAnalysis
```

## Requirements

- Visual Studio 2026 (MSVC x64) and CMake 4.2 or newer for the preset
- Qt 6 with Widgets and OpenGLWidgets
- VTK 9.7 built with Qt support (`GUISupportQt`)

If Qt or VTK is installed elsewhere, change `Qt6_DIR` and `VTK_DIR` in
`CMakePresets.json`.

## Build and run

```powershell
cmake --preset default
cmake --build --preset release
.\build\bin\Release\MeshInspector.exe
```

The build copies the Qt and VTK DLLs next to the executable.

To debug, use the `relwithdebinfo` build preset. The installed VTK has Release
libraries only, so a Debug build of the GUI is rejected at configure time.

To build only the core libraries and the console demo, without Qt or VTK, pass
`-DMESHINSPECTOR_BUILD_GUI=OFF`. CI does this.
