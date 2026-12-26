#pragma once
#include "Mesh.h"
#include <unordered_map>

namespace meshcore {
    struct MeshStatistics{
        size_t vertexCount = 0;
        size_t cellCount = 0;

        Bounds bounds;
        std::unordered_map<CellType, size_t> cellTypeCounts;

        size_t totalEdgeCount = 0;
        double minEdgeLength = 0.0;
        double maxEdgeLength = 0.0;
        double avgEdgeLength = 0.0;

        [[nodiscard]] Vec3 Extents()const {
            if (!bounds.valid) {
                return {0.0, 0.0, 0.0};
            }
            return {bounds.max.x - bounds.min.x, bounds.max.y - bounds.min.y, bounds.max.z - bounds.min.z};
        }
    };

    struct CellQualityInfo {
      uint32_t cellId = 0;
      CellType cellType = CellType::Unknown;

        double minEdgeLength = 0.0;
        double maxEdgeLength = 0.0;
        double avgEdgeLength = 0.0;
        double aspectRatio = 0.0;
        double area = 0.0;
        bool degenerate = false;
    };

    // struct MeshQualitySummary {
    //     double minAspectRatio = 0.0;
    //     double maxAspectRatio = 0.0;
    //     double avgAspectRatio = 0.0;
    //
    //     std::vector<uint32_t> badAspectRatioCells;
    //     std::vector<uint32_t> degenerateCells;
    //     std::vector<uint32_t> smallEdgeCells;
    //
    // };

    struct MeshQualitySummary {
        std::vector<CellQualityInfo> perCell;
    };
}