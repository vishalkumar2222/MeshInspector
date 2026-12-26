#pragma once
#include <vtkSmartPointer.h>

#include "Mesh.h"

class vtkPolyData;

namespace meshrendering {
    // Copies the surface cells and lines of a mesh into VTK. Solid cells are
    // skipped. Every cell index must refer to an existing vertex.
    [[nodiscard]] vtkSmartPointer<vtkPolyData> ToPolyData(const meshcore::Mesh& mesh);
}
