#pragma once
#include "MeshStatistics.h"
#include "Mesh.h"

namespace meshanalysis {
    class MeshQualityCalculator {
    public:
        meshcore::CellQualityInfo ComputeCellInfo(const meshcore::Mesh& mesh, uint32_t cell_id) const;

        meshcore::MeshQualitySummary ComputeSummary(const meshcore::Mesh& mesh) const;
    };
}
