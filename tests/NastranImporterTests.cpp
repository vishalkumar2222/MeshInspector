#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "Check.h"
#include "NastranImporter.h"

namespace {
    using meshcore::CellType;
    using meshio::ImportResult;
    using meshio::ImportStatus;

    ImportResult Import(const std::string& content, const meshio::ProgressCallback& progress = {},
                        const std::string& name = "meshinspector_test.nas") {
        const auto path = std::filesystem::temp_directory_path() / name;
        std::ofstream(path, std::ios::binary) << content;
        ImportResult result = meshio::ImportMesh(path, progress);
        std::filesystem::remove(path);
        return result;
    }

    void CheckFails(const std::string& content, const std::string& expected) {
        const ImportResult result = Import(content);
        CHECK(result.status == ImportStatus::Failed);
        CHECK(result.mesh.Empty());
        CHECK(result.warnings.empty());
        if (result.error.find(expected) == std::string::npos) {
            std::cerr << "expected error '" << expected << "', got '" << result.error << "'\n";
            ++failures;
        }
    }

    // One triangle with corners (0,0,0), (1.5,0,0) and (0,-0.0025,2).
    void CheckTriangle(const ImportResult& result) {
        if (!result.error.empty()) std::cerr << result.error << "\n";
        CHECK(result.status == ImportStatus::Ok);
        CHECK(result.warnings.empty());
        CHECK(result.mesh.vertices.size() == 3);
        CHECK(result.mesh.cells.size() == 1);
        if (result.mesh.cells.size() != 1 || result.mesh.vertices.size() != 3) return;
        const auto& cell = result.mesh.cells[0];
        CHECK(cell.type == CellType::Triangle);
        CHECK(cell.originalId == 77);
        const auto& b = result.mesh.vertices[cell.indices[1]].position;
        const auto& c = result.mesh.vertices[cell.indices[2]].position;
        CHECK(b.x == 1.5 && b.y == 0.0 && b.z == 0.0);
        CHECK(c.x == 0.0 && c.y == -0.0025 && c.z == 2.0);
    }

    const std::string Short =
        "SOL 101\n"
        "CEND\n"
        "TITLE = GRID CHECK, PART 1\n"
        "BEGIN BULK\n"
        "$ a comment, with a comma\n"
        "GRID          10              0.      0.      0.\n"
        "GRID         200       0     1.5\n"
        "GRID        3000              0. -2.5-3    2.+0       0\n"
        "CTRIA3        77       1      10     200    3000\n"
        "PSHELL         1       1     0.1\n"
        "ENDDATA\n"
        "CTRIA3   this is after the end\n";

    const std::string Long =
        "GRID*                 10                              0.              0.*A\n"
        "*A                    0.\n"
        "GRID*                200                             1.5              0.\n"
        "*                     0.\n"
        "GRID*               3000                              0.       -2.500D-3\n"
        "*                 2.0E+0\n"
        "CTRIA3*               77               1              10             200\n"
        "*                   3000\n";

    const std::string Commas =
        "grid,10,,0.,0.,0.\n"
        "GRID, 200, 0, +1.5\n"
        "GRID*,3000,,0.,-.0025,*\n"
        "*,2.\n"
        "CTRIA3,77,1,10,200,3000 $ comment\n";

    std::string Replace(std::string text, const std::string& from, const std::string& to) {
        return text.replace(text.find(from), from.size(), to);
    }

    void ReadsAllLayouts() {
        CheckTriangle(Import(Short));
        CheckTriangle(Import(Long));
        CheckTriangle(Import(Commas));
        CheckTriangle(Import(Commas, {}, "meshinspector_test.BDF"));
        CheckTriangle(Import("GRID\t10\nGRID\t200\t\t1.5\nGRID\t3000\t\t\t-.0025\t2.\nCTRIA3\t77\t1\t10\t200\t3000\n"));
        // Elements may come before their points, and lines may end in CR LF.
        CheckTriangle(Import("CTRIA3,77,1,10,200,3000\r\nGRID,10\r\n\r\nGRID,200,,1.5\r\nGRID,3000,,,-2.5-3,2.\r\n"));
        // The same point twice is allowed.
        CheckTriangle(Import(Commas + "GRID,10,,0.,0.,0.\n"));
    }

    std::string Grids(int count) {
        std::string out;
        for (int i = 1; i <= count; ++i) {
            out += "GRID," + std::to_string(i) + ",," + std::to_string(i) + ".,0.,0.\n";
        }
        return out;
    }

    void ReadsEveryElementType() {
        const auto result = Import(Grids(8) +
                                   "CQUAD4,1,1,1,2,3,4\n"
                                   "CTETRA,2,1,1,2,3,4\n"
                                   "CHEXA,3,1,1,2,3,4,5,6,+\n"
                                   "+,7,8\n"
                                   "CPENTA         4       1       1       2       3       4       5       6\n"
                                   "CPYRAM,5,1,1,2,3,4,5\n"
                                   "CHEXA          6       1       1       2       3       4       5       6+H\n"
                                   "+H             7       8\n"
                                   "CHEXA          7       1       1       2       3       4       5       6\n"
                                   "               7       8\n");
        CHECK(result.status == ImportStatus::Ok);
        CHECK(result.warnings.empty());
        const std::vector<std::pair<CellType, size_t>> expected = {
            {CellType::Quad, 4}, {CellType::Tetra, 4}, {CellType::Hexa, 8}, {CellType::Prism, 6},
            {CellType::Pyramid, 5}, {CellType::Hexa, 8}, {CellType::Hexa, 8}};
        CHECK(result.mesh.cells.size() == expected.size());
        for (size_t i = 0; i < result.mesh.cells.size() && i < expected.size(); ++i) {
            const auto& cell = result.mesh.cells[i];
            CHECK(cell.type == expected[i].first);
            CHECK(cell.originalId == i + 1);
            CHECK(cell.indices.size() == expected[i].second);
            for (size_t k = 0; k < cell.indices.size(); ++k) {
                CHECK(cell.indices[k] == k);
            }
        }
    }

    void ReportsWhatItLeavesOut() {
        const auto result = Import("INCLUDE 'other.bdf'\n" + Grids(10) +
                                   "CTETRA,1,1,1,2,3,4,5,6\n,7,8,9,10\n"
                                   "CTETRA,2,1,1,2,3,4\n"
                                   "CBAR,3,1,1,2,0.,0.,1.\nCBAR,4,1,2,3,0.,0.,1.\nRBE2,5,1,123456,2\n"
                                   "FORCE,1,1,,1.,1.,0.,0.\n");
        CHECK(result.status == ImportStatus::Ok);
        CHECK(result.mesh.cells.size() == 2);
        CHECK(result.warnings.size() == 3);
        if (result.warnings.size() == 3) {
            CHECK(result.warnings[0] == "These element types are not shown: CBAR (2), RBE2 (1).");
            CHECK(result.warnings[1].find("straight edges: 1.") != std::string::npos);
            CHECK(result.warnings[2].find("INCLUDE") != std::string::npos);
        }
    }

    void RejectsWhatItCannotReadCorrectly() {
        CheckFails("", "empty");
        CheckFails("hello\n", "no elements");
        CheckFails(Grids(2) + "CBAR,3,1,1,2\n", "It has only: CBAR (1).");
        CheckFails("GRID,1,5,0.,0.,0.\n", "Line 1: GRID 1 uses coordinate system 5.");
        CheckFails("GRDSET,,5\n" + Grids(3) + "CTRIA3,1,1,1,2,3\n", "GRDSET");
        CheckFails(Replace(Commas, "+1.5", "1.x"), "Line 2: GRID 200 has an invalid coordinate '1.x'");
        CheckFails(Replace(Commas, "+1.5", "inf"), "invalid coordinate");
        CheckFails(Replace(Commas, "grid,10", "grid,ten"), "Line 1: GRID has an invalid ID 'ten'");
        CheckFails(Commas + "GRID,10,,1.,0.,0.\n", "Line 6: GRID 10 is defined twice");
        CheckFails(Commas + "CTRIA3,78,1,10,200\n", "Line 6: CTRIA3 78 has a missing or invalid point ID (point 3)");
        CheckFails(Grids(6) + "CHEXA,9,1,1,2,3,4,5,6\n", "Line 7: CHEXA 9 has a missing or invalid point ID (point 7)");
        CheckFails(Commas + "CTRIA3,78,1,10,200,9\n", "Element 78 uses GRID 9, which is not in the file.");

        const auto unknown = Import("x", {}, "meshinspector_test.obj");
        CHECK(unknown.status == ImportStatus::Failed);
        CHECK(unknown.error.find("not supported") != std::string::npos);
    }

    void ReportsProgressAndCancels() {
        const std::string content = Grids(60000) + "CTRIA3,1,1,1,2,3\n";
        std::vector<double> seen;
        CHECK(Import(content, [&](double f) { seen.push_back(f); return true; }).status == ImportStatus::Ok);
        CHECK(seen.size() > 4 && seen.front() == 0.0 && seen.back() == 1.0);
        for (size_t i = 1; i < seen.size(); ++i) {
            CHECK(seen[i] >= seen[i - 1]);
        }
        int calls = 0;
        const auto cancelled = Import(content, [&](double) { return ++calls < 3; });
        CHECK(cancelled.status == ImportStatus::Cancelled);
        CHECK(cancelled.mesh.Empty() && calls == 3);
    }
}

int main() {
    ReadsAllLayouts();
    ReadsEveryElementType();
    ReportsWhatItLeavesOut();
    RejectsWhatItCannotReadCorrectly();
    ReportsProgressAndCancels();
    return Finish();
}
