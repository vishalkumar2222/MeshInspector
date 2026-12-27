# MeshInspector

A C++17 desktop application for inspecting 3D meshes, and the base for GPU-based
clipping. The UI uses Qt 6 and rendering uses VTK 9.7.

The application opens STL and Nastran files in the background with a progress bar, draws the
mesh and shows its main facts. Mesh edges can be turned on and off, and
buttons show the mesh from the front, right, top or an isometric direction. X, Y and Z
planes clip the mesh on the GPU, and the cut can be filled if the mesh is closed. A filled cut
shows the edges of the elements it goes through.

From Nastran files (`.nas`, `.bdf`, `.dat`) it reads `GRID` points and `CTRIA3`,
`CQUAD4`, `CTETRA`, `CHEXA`, `CPENTA` and `CPYRAM` elements. Local coordinate
systems and `INCLUDE` files are not supported.

![A clipped pipe with its element edges on the cut](packaging/images/clipped-pipe.png)

## Download

Get the Windows zip from the [Releases](https://github.com/vishalkumar2222/MeshInspector/releases)
page, extract all of it, and run `MeshInspector.exe`. It needs 64-bit Windows 10 or 11 and a
graphics driver with OpenGL 3.2 or newer. The application is not signed, so Windows may show a
warning when you first start it. Two small meshes to try are in the `samples` folder.

## Project structure

```
MeshInspector/
├── CMakeLists.txt
├── CMakePresets.json        # Qt and VTK locations, generator
├── cmake/Dependencies.cmake # find_package for Qt and VTK
├── src/
│   ├── MeshCore/            # Mesh data structures (no dependencies)
│   ├── MeshAnalysis/        # Topology, quality, statistics, validation
│   ├── MeshIo/              # STL and Nastran importers
│   ├── MeshRendering/       # VTK code, no Qt; GPU clipping belongs here
│   └── MeshUi/              # Qt widgets and main window
├── apps/MeshInspector/      # The application
├── packaging/               # Makes the download for a release
├── examples/AnalysisDemo/   # Console demo of MeshAnalysis
└── tests/                   # Unit tests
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

Run the tests with:

```powershell
ctest --preset release
```

To make a download for people without Qt or VTK, run:

```powershell
powershell -ExecutionPolicy Bypass -File packaging\package.ps1 -Version 0.1.0
```

It writes a zip for a GitHub release and the files for a public repository to
`build\release`. Neither contains source code. If you change the Qt or VTK version,
update `packaging/THIRD-PARTY-NOTICES.txt` too.

To debug, use the `relwithdebinfo` build preset. The installed VTK has Release
libraries only, so a Debug build of the GUI is rejected at configure time.

To build only the core libraries, tests and the console demo, without Qt or VTK, pass
`-DMESHINSPECTOR_BUILD_GUI=OFF`. CI does this.

## License

Mesh Inspector is under the [MIT License](LICENSE). The download also contains Qt, VTK and the
Visual C++ runtime, which have their own licenses; see
[THIRD-PARTY-NOTICES.txt](packaging/THIRD-PARTY-NOTICES.txt).
