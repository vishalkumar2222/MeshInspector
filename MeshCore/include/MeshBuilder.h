#pragma once
#include <cstdint>

#include "Mesh.h"

namespace meshcore {
    class MeshBuilder {
        public:
        uint32_t AddVertex(const Vec3& position);
        uint32_t AddTriangle(const uint32_t v1, const uint32_t v2, const uint32_t v3);
        uint32_t AddQuad(const uint32_t v1, const uint32_t v2, const uint32_t v3, const uint32_t v4);

        const Mesh& GetMesh() const;
        Mesh&& Move();

    private:
        Mesh mesh_;
    };
}
