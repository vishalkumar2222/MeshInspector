#pragma once
#include <functional>
#include <string>

#include "Mesh.h"

namespace meshio {
    // Called during an import with the fraction done, from 0 to 1. Return false
    // to cancel. It runs on the thread that called Import.
    using ProgressCallback = std::function<bool(double fraction)>;

    enum class ImportStatus {
        Ok,
        Cancelled,
        Failed
    };

    struct ImportResult {
        ImportStatus status = ImportStatus::Failed;
        meshcore::Mesh mesh; // Empty unless status is Ok.
        std::string error;   // Set only when status is Failed.
    };
}
