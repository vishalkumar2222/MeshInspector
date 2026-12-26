#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

#include "Mesh.h"

namespace meshcore {
    class MeshBuilder {
        public:
        void Reserve(size_t vertexCount, size_t cellCount);
        uint32_t AddVertex(const Vec3& position);
        uint32_t AddTriangle(const uint32_t v1, const uint32_t v2, const uint32_t v3);
        uint32_t AddQuad(const uint32_t v1, const uint32_t v2, const uint32_t v3, const uint32_t v4);

        const Mesh& GetMesh() const;
        Mesh&& Move();

    private:
        uint32_t AddCell(CellType type, std::vector<VertexId> indices);

        Mesh mesh_;
    };
}
