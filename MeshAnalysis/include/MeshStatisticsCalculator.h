#pragma once
#include "meshcore/Mesh.h"
#include "meshcore/MeshStatistics.h"

namespace meshanalysis {
    class MeshStatisticsCalculator {
        public:
        meshcore::MeshStatistics Compute(const meshcore::Mesh& mesh) const;
    };
}
