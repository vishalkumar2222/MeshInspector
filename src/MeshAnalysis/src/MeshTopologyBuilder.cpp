#include "MeshTopologyBuilder.h"

namespace meshanalysis {

    namespace {
        void AddEdge(const meshcore::Mesh& mesh, uint32_t cellId, uint32_t a, uint32_t b, meshcore::MeshTopology& topology) {
            if (a >= mesh.vertices.size() || b >= mesh.vertices.size()) {
                return;
            }
            meshcore::EdgeKey edgeKey(a, b);
            auto it = topology.edges.find(edgeKey);
            if (it == topology.edges.end()) {
                meshcore::EdgeInfo info;
                info.key = edgeKey;
                info.incidentCells.push_back(cellId);
                info.length = meshcore::Distance(mesh.vertices[a].position, mesh.vertices[b].position);
                topology.edges.emplace(edgeKey, std::move(info));
            }else {
                it->second.incidentCells.push_back(cellId);
            }
        }
    }

    meshcore::MeshTopology MeshTopologyBuilder::Build(const meshcore::Mesh &mesh) const {
        meshcore::MeshTopology topology;
        topology.vertexToCells.resize(mesh.vertices.size());
        for (uint32_t cellId = 0; cellId < static_cast<uint32_t>(mesh.cells.size()); ++cellId) {
            const meshcore::Cell &cell = mesh.cells[cellId];

            for (uint32_t vi : cell.indices) {
                if (vi < topology.vertexToCells.size()) {
                    topology.vertexToCells[vi].push_back(cellId);
                }
            }
            if (cell.indices.size() < 2) {
                continue;
            }

            switch (cell.type) {
                case meshcore::CellType::Triangle:
                case meshcore::CellType::Quad:
                case meshcore::CellType::Polygon: {
                    const size_t n = cell.indices.size();
                    for (size_t i = 0; i < n; ++i) {
                        const uint32_t a = cell.indices[i];
                        const uint32_t b = cell.indices[(i + 1) % n];
                        AddEdge(mesh, cellId, a, b, topology);
                    }
                    break;
                }
                case meshcore::CellType::Line:
                    AddEdge(mesh, cellId, cell.indices[0], cell.indices[1], topology);
                    break;
                default:
                    break;
            }
        }
        return topology;
    }
}
