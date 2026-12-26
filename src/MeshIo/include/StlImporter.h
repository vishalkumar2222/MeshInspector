#pragma once
#include <filesystem>

#include "MeshImport.h"

namespace meshio {
    // Reads binary and text STL files. Corners at exactly the same position
    // become one vertex, so neighbouring triangles share edges.
    class StlImporter {
    public:
        [[nodiscard]] ImportResult Import(const std::filesystem::path& path,
                                          const ProgressCallback& progress = {}) const;
    };
}
