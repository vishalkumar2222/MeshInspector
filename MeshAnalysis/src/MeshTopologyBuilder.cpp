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

        return topology;
    }
}
