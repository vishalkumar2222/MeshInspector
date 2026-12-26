#include "MeshBuilder.h"

#include <utility>

namespace meshcore {

    void MeshBuilder::Reserve(size_t vertexCount, size_t cellCount) {
        mesh_.vertices.reserve(vertexCount);
        mesh_.cells.reserve(cellCount);
    }

    uint32_t MeshBuilder::AddVertex(const Vec3& position) {
        mesh_.vertices.push_back({position});
        return static_cast<uint32_t>(mesh_.vertices.size() - 1);
    }

    uint32_t MeshBuilder::AddTriangle(uint32_t v1, uint32_t v2, uint32_t v3) {
        return AddCell(CellType::Triangle, {v1, v2, v3});
    }

    uint32_t MeshBuilder::AddQuad(uint32_t v1, uint32_t v2, uint32_t v3, uint32_t v4) {
        return AddCell(CellType::Quad, {v1, v2, v3, v4});
    }

    uint32_t MeshBuilder::AddCell(CellType type, std::vector<VertexId> indices) {
        const auto id = static_cast<uint32_t>(mesh_.cells.size());
        mesh_.cells.push_back({type, std::move(indices), id});
        return id;
    }

    const Mesh& MeshBuilder::GetMesh() const { return mesh_; }

    Mesh&& MeshBuilder::Move() { return std::move(mesh_); }
}
