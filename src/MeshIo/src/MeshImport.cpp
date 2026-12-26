#include "MeshImport.h"

#include "ImportSupport.h"
#include "NastranImporter.h"
#include "StlImporter.h"

namespace meshio {

    ImportResult ImportMesh(const std::filesystem::path& path, const ProgressCallback& progress) {
        auto extension = path.extension().u8string();
        const auto is = [&extension](const char* expected) {
            const std::string text = expected;
            return std::equal(extension.begin(), extension.end(), text.begin(), text.end(),
                              [](auto a, char b) { return detail::ToUpper(static_cast<char>(a)) == b; });
        };
        if (is(".STL")) {
            return StlImporter().Import(path, progress);
        }
        if (is(".NAS") || is(".BDF") || is(".DAT")) {
            return NastranImporter().Import(path, progress);
        }
        ImportResult result;
        result.error = "This file type is not supported. Use .stl, .nas, .bdf or .dat.";
        return result;
    }
}
