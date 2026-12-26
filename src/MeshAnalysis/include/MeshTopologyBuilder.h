#pragma once
#include "MeshBuilder.h"
#include "MeshTopology.h"

namespace meshanalysis {
    class MeshTopologyBuilder {
        public:
        meshcore::MeshTopology Build(const meshcore::Mesh& mesh) const;
    };
}
