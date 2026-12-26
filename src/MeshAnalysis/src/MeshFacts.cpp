#include "MeshFacts.h"

#include <algorithm>

#include "MeshQualityCalculator.h"
#include "MeshStatisticsCalculator.h"
#include "MeshTopologyBuilder.h"

namespace meshanalysis {

    MeshFacts ComputeMeshFacts(const meshcore::Mesh& mesh) {
        MeshFacts facts;
        facts.hasSolidCells = std::any_of(mesh.cells.begin(), mesh.cells.end(),
                                          [](const auto& cell) { return meshcore::IsSolid(cell.type); });
        if (facts.hasSolidCells) {
            facts.statistics = MeshStatisticsCalculator().Compute(mesh);
            return facts;
        }

        const meshcore::MeshTopology topology = MeshTopologyBuilder().Build(mesh);
        facts.statistics = MeshStatisticsCalculator().Compute(mesh, &topology);
        for (const auto& [key, edge] : topology.edges) {
            if (edge.incidentCells.size() == 1) {
                ++facts.boundaryEdgeCount;
            }
        }
        for (const auto& cell : MeshQualityCalculator().Compute(mesh).perCell) {
            facts.maxAspectRatio = std::max(facts.maxAspectRatio, cell.aspectRatio);
        }
        return facts;
    }
}
