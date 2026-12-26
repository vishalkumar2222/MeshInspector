#pragma once
#include <vtkSmartPointer.h>

#include "Mesh.h"

class vtkPolyData;

namespace meshrendering {
    // Converts a mesh to what is drawn: lines, surface cells and the outer faces of
    // solid cells. Every cell index must refer to an existing vertex. Solid cells
    // use the Nastran point order.
    [[nodiscard]] vtkSmartPointer<vtkPolyData> ToPolyData(const meshcore::Mesh& mesh);

    // The volume inside a closed surface, negative if its faces point inwards. Zero if
    // the surface has holes or neighbouring faces that point to opposite sides.
    [[nodiscard]] double EnclosedVolume(vtkPolyData* surface);
}
