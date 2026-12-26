#include "MeshStatisticsCalculator.h"

#include "MeshTopology.h"

namespace meshanalysis {
    using namespace meshcore;

    namespace {
        void UpdateMinMax(double value, double& min, double& max) {
            min = std::min(min, value);
            max = std::max(max, value);
        }

        bool IsSurfaceCell(CellType type) {
            return type == CellType::Triangle || type == CellType::Quad || type == CellType::Polygon;
        }
    }

    meshcore::MeshStatistics meshanalysis::MeshStatisticsCalculator::Compute(const meshcore::Mesh &mesh) const {
        (void)mesh;
        return Compute(mesh, nullptr);
    }

    meshcore::Bounds MeshStatisticsCalculator::ComputeBounds(const meshcore::Mesh &mesh) const {
        Bounds bounds;
        if (mesh.vertices.empty()) {
            return bounds;
        }

        bounds.min = mesh.vertices[0].position;
        bounds.max = mesh.vertices[0].position;
        bounds.valid = true;
        for (const auto& vertex : mesh.vertices) {
            bounds.min.x = std::min(bounds.min.x, vertex.position.x);
            bounds.max.x = std::max(bounds.max.x, vertex.position.x);
            bounds.min.y = std::min(bounds.min.y, vertex.position.y);
            bounds.max.y = std::max(bounds.max.y, vertex.position.y);
            bounds.min.z = std::min(bounds.min.z, vertex.position.z);
            bounds.max.z = std::max(bounds.max.z, vertex.position.z);
        }

        return bounds;
    }

    void MeshStatisticsCalculator::ComputeCellTypeCounts(const meshcore::Mesh &mesh,
        meshcore::MeshStatistics &statistics) const {

        for (const auto& cell : mesh.cells) {
            ++statistics.cellTypeCounts[cell.type];
        }
    }

    void MeshStatisticsCalculator::ComputeEdgeStatisticsFromTopology(const meshcore::MeshTopology &topology,
        meshcore::MeshStatistics &stats) const {

        if (topology.edges.empty()) {
            return;
        }

        double minEdge = std::numeric_limits<double>::max();
        double maxEdge = std::numeric_limits<double>::lowest();
        double sumEdge = 0.0;
        size_t count = 0;
        for (const auto& kv : topology.edges) {
            const EdgeInfo& edge = kv.second;
            UpdateMinMax(edge.length, minEdge, maxEdge);
            sumEdge += edge.length;
            ++count;
        }
        if (count > 0) {
            stats.totalEdgeCount = count;
            stats.minEdgeLength = minEdge;
            stats.maxEdgeLength = maxEdge;
            stats.avgEdgeLength = sumEdge / static_cast<double>(count);
        }
    }

    void MeshStatisticsCalculator::ComputeEdgeStatisticsFallback(const meshcore::Mesh &mesh,
        meshcore::MeshStatistics &stats) const {
        double minEdgeLength = std::numeric_limits<double>::max();
        double maxEdgeLength = std::numeric_limits<double>::lowest();
        double sumEdgeLength = 0.0;
        size_t count = 0;
        for (const auto& cell : mesh.cells) {
            if (cell.indices.size() < 2) {
                continue; // Not enough vertices to form an edge
            }
            if (IsSurfaceCell(cell.type)) {
                const size_t n = cell.indices.size();
                for (size_t i = 0; i < n; ++i) {
                    const uint32_t a = cell.indices[i];
                    const uint32_t b = cell.indices[(i + 1) % n];

                    if (a >= mesh.vertices.size() || b >= mesh.vertices.size()) {
                        continue; // Invalid vertex index
                    }

                    const double len = Distance(mesh.vertices[a].position, mesh.vertices[b].position);
                    UpdateMinMax(len, minEdgeLength, maxEdgeLength);
                    sumEdgeLength += len;
                    ++count;
                }
            }
            else if (cell.type == CellType::Line && cell.indices.size() >= 2) {
                const uint32_t a = cell.indices[0];
                const uint32_t b = cell.indices[1];
                if (a < mesh.vertices.size() && b < mesh.vertices.size()) {
                    const double len = Distance(mesh.vertices[a].position, mesh.vertices[b].position);
                    UpdateMinMax(len, minEdgeLength, maxEdgeLength);
                    sumEdgeLength += len;
                    ++count;
                }
            }
        }
        if (count > 0) {
            stats.totalEdgeCount = count;
            stats.minEdgeLength = minEdgeLength;
            stats.maxEdgeLength = maxEdgeLength;
            stats.avgEdgeLength = sumEdgeLength / static_cast<double>(count);
        }
    }

    meshcore::MeshStatistics MeshStatisticsCalculator::Compute(const meshcore::Mesh &mesh,
        const meshcore::MeshTopology *topology) const {

        MeshStatistics stats;
        stats.vertexCount = mesh.vertices.size();
        stats.cellCount = mesh.cells.size();
        stats.bounds = ComputeBounds(mesh);

        ComputeCellTypeCounts(mesh, stats);

        if (topology != nullptr) {
            ComputeEdgeStatisticsFromTopology(*topology, stats);
        }else {
            ComputeEdgeStatisticsFallback(mesh, stats);
        }
        return stats;
    }
}
