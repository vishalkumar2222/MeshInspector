#include "MeshQualityCalculator.h"
#include "Mesh.h"
#include <algorithm>
#include <limits>
#include <numeric>
#include <vector>

namespace meshanalysis {

    using namespace meshcore;

    namespace {
        double TriangleArea(const Vec3& p0, const Vec3& p1, const Vec3& p2) {
            const Vec3& e1 = p1 - p0;
            const Vec3& e2 = p2 - p0;
            return 0.5 * Length(Cross(e1, e2));
        }

        std::vector<double> CollectSurfaceEdgeLengths(const Mesh& mesh, const Cell& cell) {
            std::vector<double> edges;
            if (cell.indices.size() < 2) {
                return edges;
            }

            const size_t n = cell.indices.size();
            edges.reserve(n);
            for (size_t i = 0; i < n; ++i) {
                const uint32_t ia = cell.indices[i];
                const uint32_t ib = cell.indices[(i+1) % n];

                if (ia >= mesh.vertices.size() || ib >= mesh.vertices.size()) {
                    continue; // Invalid vertex index, skip
                }
                edges.push_back((Distance(mesh.vertices[ia].position, mesh.vertices[ib].position)));
            }
            return edges;
        }

    }

    meshcore::CellQualityInfo MeshQualityCalculator::ComputeCellInfo(const meshcore::Mesh &mesh,
        uint32_t cell_id) const {
        (void)mesh;
        (void)cell_id;
        return meshcore::CellQualityInfo();
    }

    meshcore::MeshQualitySummary MeshQualityCalculator::Compute(const meshcore::Mesh &mesh) const {
        MeshQualitySummary out;
        out.perCell.resize(mesh.cells.size());
        for (uint32_t cellId = 0; cellId < static_cast<uint32_t>(mesh.cells.size()); ++cellId) {
            const Cell& cell = mesh.cells[cellId];
            CellQualityInfo info;
            info.cellId = cellId;
            info.cellType = cell.type;

            const std::vector<double> edges = CollectSurfaceEdgeLengths(mesh, cell);

            if (!edges.empty()) {
                info.minEdgeLength = *std::min_element(edges.begin(), edges.end());
                info.maxEdgeLength = *std::max_element(edges.begin(), edges.end());
                info.avgEdgeLength = std::accumulate(edges.begin(), edges.end(), 0.0) / edges.size();

                if (info.minEdgeLength > std::numeric_limits<double>::epsilon()) {
                    info.aspectRatio = info.maxEdgeLength / info.minEdgeLength;
                }
            }

            if (cell.type == CellType::Triangle && cell.indices.size() >= 3) {
                const Vec3& p0 = mesh.vertices[cell.indices[0]].position;
                const Vec3& p1 = mesh.vertices[cell.indices[1]].position;
                const Vec3& p2 = mesh.vertices[cell.indices[2]].position;
                info.area = TriangleArea(p0, p1, p2);
            }
            else if (cell.type == CellType::Quad && cell.indices.size() >= 4) {
                const Vec3& p0 = mesh.vertices[cell.indices[0]].position;
                const Vec3& p1 = mesh.vertices[cell.indices[1]].position;
                const Vec3& p2 = mesh.vertices[cell.indices[2]].position;
                const Vec3& p3 = mesh.vertices[cell.indices[3]].position;
                info.area = TriangleArea(p0, p1, p2) + TriangleArea(p0, p2, p3);
            }
            else if (cell.type == CellType::Polygon && cell.indices.size() >= 3) {
                // For polygons, we can use a simple fan triangulation to compute the area
                const Vec3& p0 = mesh.vertices[cell.indices[0]].position;
                double area = 0.0;
                for (size_t i = 1; i < cell.indices.size() - 1; ++i) {
                    const Vec3& p1 = mesh.vertices[cell.indices[i]].position;
                    const Vec3& p2 = mesh.vertices[cell.indices[i + 1]].position;
                    area += TriangleArea(p0, p1, p2);
                }
                info.area = area;
            }
            info.degenerate = (info.area <= std::numeric_limits<double>::epsilon());
            out.perCell[cellId] = info;
        }
        return out;
    }
}