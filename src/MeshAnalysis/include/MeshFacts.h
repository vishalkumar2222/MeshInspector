#pragma once
#include <cstddef>

#include "Mesh.h"
#include "MeshStatistics.h"

namespace meshanalysis {
    // The summary shown in the inspector panel.
    struct MeshFacts {
        // Edge counts and quality cover surface cells only, so they are not
        // computed when the mesh has solid cells.
        bool hasSolidCells = false;
        meshcore::MeshStatistics statistics;
        size_t boundaryEdgeCount = 0; // Edges used by exactly one cell.
        double maxAspectRatio = 0.0;  // Cells with a zero-length edge are left out.
    };

    [[nodiscard]] MeshFacts ComputeMeshFacts(const meshcore::Mesh& mesh);
}
