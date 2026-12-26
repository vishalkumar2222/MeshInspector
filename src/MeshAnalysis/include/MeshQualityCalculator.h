#pragma once
#include "MeshStatistics.h"
#include "Mesh.h"

namespace meshanalysis {
    class MeshQualityCalculator {
    public:
        meshcore::MeshQualitySummary Compute(const meshcore::Mesh& mesh) const;
    };
}
