#pragma once
#include "Mesh.h"
#include "MeshStatistics.h"

namespace meshanalysis {
    class MeshStatisticsCalculator {
        public:
        meshcore::MeshStatistics Compute(const meshcore::Mesh& mesh) const;
    };
}
