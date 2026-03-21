#include "MeshQualityCalculator.h"

namespace meshanalysis {
    meshcore::CellQualityInfo MeshQualityCalculator::ComputeCellInfo(const meshcore::Mesh &mesh,
        uint32_t cell_id) const {
        (void)mesh;
        (void)cell_id;
        return meshcore::CellQualityInfo();
    }

    meshcore::MeshQualitySummary MeshQualityCalculator::ComputeSummary(const meshcore::Mesh &mesh) const {
        (void)mesh;
        return meshcore::MeshQualitySummary();
    }
}