#pragma once
#include "Mesh.h"
#include "MeshStatistics.h"

namespace meshcore {
    struct MeshTopology;
}

namespace meshanalysis {
    class MeshStatisticsCalculator {
        public:
        meshcore::MeshStatistics Compute(const meshcore::Mesh& mesh) const;

        meshcore::MeshStatistics Compute(const meshcore::Mesh& mesh, const meshcore::MeshTopology* topology) const;

    private:
        meshcore::Bounds ComputeBounds(const meshcore::Mesh& mesh) const;

        void ComputeCellTypeCounts(const meshcore::Mesh& mesh, meshcore::MeshStatistics& statistics) const;

        void ComputeEdgeStatisticsFromTopology(const meshcore::MeshTopology& topology, meshcore::MeshStatistics& stats) const;

        void ComputeEdgeStatisticsFallback(const meshcore::Mesh& mesh, meshcore::MeshStatistics& stats) const;

    };
}
