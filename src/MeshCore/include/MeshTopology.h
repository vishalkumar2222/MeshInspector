#pragma once
#include <vector>
#include <unordered_map>
#include "EdgeKey.h"

namespace meshcore {

    struct EdgeInfo {
        EdgeKey key;
        std::vector<uint32_t> incidentCells;
        double length = 0.0;
    };

    struct MeshTopology {
        std::unordered_map<EdgeKey, EdgeInfo, EdgeKeyHash> edges;
        std::vector<std::vector<uint32_t>> vertexToCells;
    };
}