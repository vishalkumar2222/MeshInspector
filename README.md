# MeshInspector

A CMake-based C++ library for storing and inspecting 3D triangle meshes.

## Features

- Add and query vertices and triangular faces
- Validate mesh integrity (all face indices reference existing vertices)
- Compute axis-aligned bounding boxes
- Compute surface area
- Full unit-test coverage via Google Test

## Project Structure

```
MeshInspector/
├── CMakeLists.txt          # Root build configuration
├── include/
│   └── meshinspector/
│       └── mesh.h          # Public library API
├── src/
│   └── mesh.cpp            # Library implementation
└── tests/
    ├── CMakeLists.txt      # Test build configuration
    └── test_mesh.cpp       # Google Test unit tests
```

## Requirements

- CMake 3.14 or newer
- A C++17-compatible compiler (GCC, Clang, MSVC)
- Internet access during the first build (Google Test is fetched automatically via `FetchContent`)

## Build

```bash
# Configure
cmake -B build -DCMAKE_BUILD_TYPE=Release

# Build library + tests
cmake --build build --parallel

# Run tests
cd build && ctest --output-on-failure
```

To build **without** tests:

```bash
cmake -B build -DMESHINSPECTOR_BUILD_TESTS=OFF
cmake --build build --parallel
```

## Quick Example

```cpp
#include "meshinspector/mesh.h"

MeshInspector::Mesh mesh;
mesh.addVertex(0.0f, 0.0f, 0.0f);
mesh.addVertex(1.0f, 0.0f, 0.0f);
mesh.addVertex(0.0f, 1.0f, 0.0f);
mesh.addFace(0, 1, 2);

auto box  = mesh.getBoundingBox();
float area = mesh.getSurfaceArea(); // 0.5
```