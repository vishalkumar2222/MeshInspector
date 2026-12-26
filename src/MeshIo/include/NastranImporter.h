#pragma once
#include <filesystem>

#include "MeshImport.h"

namespace meshio {
    // Reads the mesh from a Nastran bulk data file: GRID points and CTRIA3, CQUAD4,
    // CTETRA, CHEXA, CPENTA and CPYRAM elements, in short, long and comma-separated
    // layouts. Cell::originalId holds the Nastran element ID.
    //
    // Solids with mid-edge points are read by their corners. That, other element
    // types and INCLUDE files are reported in ImportResult::warnings. Points in a
    // local coordinate system make the import fail.
    class NastranImporter {
    public:
        [[nodiscard]] ImportResult Import(const std::filesystem::path& path,
                                          const ProgressCallback& progress = {}) const;
    };
}
