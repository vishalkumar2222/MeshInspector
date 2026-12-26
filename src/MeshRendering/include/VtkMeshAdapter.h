#pragma once
#include <vtkSmartPointer.h>

#include "Mesh.h"

class vtkPolyData;

namespace meshrendering {
    // Converts a mesh to what is drawn: lines, surface cells and the outer faces of
    // solid cells. Every cell index must refer to an existing vertex. Solid cells
    // use the Nastran point order.
    [[nodiscard]] vtkSmartPointer<vtkPolyData> ToPolyData(const meshcore::Mesh& mesh);
}
