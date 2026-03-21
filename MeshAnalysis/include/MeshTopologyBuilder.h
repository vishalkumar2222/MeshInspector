#pragma once
#include "meshcore/MeshBuilder.h"
#include "meshcore/MeshTopology.h"

namespace meshanalysis {
    class MeshTopologyBuilder {
        public:
        meshcore::MeshTopology Build(const meshcore::Mesh& mesh) const;
    };
}
