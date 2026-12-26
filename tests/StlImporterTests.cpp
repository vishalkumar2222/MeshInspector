#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include <vector>

#include "Check.h"
#include "MeshTopologyBuilder.h"
#include "StlImporter.h"

namespace {
    using meshio::ImportResult;
    using meshio::ImportStatus;
    using Triangle = std::vector<float>; // 9 coordinates

    // A closed tetrahedron: 4 vertices, 4 triangles, 6 edges.
    const std::vector<Triangle> Tetrahedron = {
        {0, 0, 0, 0, 1, 0, 1, 0, 0},
        {0, 0, 0, 1, 0, 0, 0, 0, 1},
        {0, 0, 0, 0, 0, 1, 0, 1, 0},
        {1, 0, 0, 0, 1, 0, 0, 0, 1},
    };

    std::string Binary(const std::vector<Triangle>& triangles, const std::string& comment = "test") {
        std::string out = comment;
        out.resize(80, ' ');
        const auto count = static_cast<uint32_t>(triangles.size());
        out.append(reinterpret_cast<const char*>(&count), 4);
        for (const Triangle& t : triangles) {
            out.append(12, '\0');
            out.append(reinterpret_cast<const char*>(t.data()), 36);
            out.append(2, '\0');
        }
        return out;
    }

    std::string Text(const std::vector<Triangle>& triangles, const std::string& newline = "\n") {
        std::string out = "solid part name" + newline;
        for (const Triangle& t : triangles) {
            out += "  facet normal 0 0 0" + newline + "    outer loop" + newline;
            for (int i = 0; i < 9; i += 3) {
                out += "      vertex " + std::to_string(t[i]) + " " + std::to_string(t[i + 1]) + " " +
                       std::to_string(t[i + 2]) + newline;
            }
            out += "    endloop" + newline + "  endfacet" + newline;
        }
        return out + "endsolid part name" + newline;
    }

    ImportResult Import(const std::string& content, const meshio::ProgressCallback& progress = {}) {
        const auto path = std::filesystem::temp_directory_path() / "meshinspector_stl_test.stl";
        std::ofstream(path, std::ios::binary) << content;
        ImportResult result = meshio::StlImporter().Import(path, progress);
        std::filesystem::remove(path);
        return result;
    }

    void CheckTetrahedron(const ImportResult& result) {
        CHECK(result.status == ImportStatus::Ok);
        CHECK(result.error.empty());
        CHECK(result.mesh.vertices.size() == 4);
        CHECK(result.mesh.cells.size() == 4);
        const auto topology = meshanalysis::MeshTopologyBuilder().Build(result.mesh);
        CHECK(topology.edges.size() == 6);
        for (const auto& edge : topology.edges) {
            CHECK(edge.second.incidentCells.size() == 2);
        }
        if (result.mesh.cells.size() == 4 && result.mesh.vertices.size() == 4) {
            const auto& last = result.mesh.vertices[result.mesh.cells[3].indices[2]].position;
            CHECK(last.x == 0.0 && last.y == 0.0 && last.z == 1.0);
            CHECK(result.mesh.cells[3].type == meshcore::CellType::Triangle);
            CHECK(result.mesh.cells[3].originalId == 3);
        }
    }

    void CheckFails(const std::string& content, const std::string& expected) {
        const ImportResult result = Import(content);
        CHECK(result.status == ImportStatus::Failed);
        CHECK(result.mesh.Empty());
        if (result.error.find(expected) == std::string::npos) {
            std::cerr << "expected error '" << expected << "', got '" << result.error << "'\n";
            ++failures;
        }
    }

    std::string Replace(std::string text, const std::string& from, const std::string& to) {
        return text.replace(text.find(from), from.size(), to);
    }

    void ReadsValidFiles() {
        CheckTetrahedron(Import(Binary(Tetrahedron)));
        CheckTetrahedron(Import(Binary(Tetrahedron, "solid but binary")));
        CheckTetrahedron(Import(Binary(Tetrahedron) + "extra"));
        CheckTetrahedron(Import(Text(Tetrahedron)));
        CheckTetrahedron(Import(Text(Tetrahedron, "\r\n")));
        CheckTetrahedron(Import(Replace(Text(Tetrahedron), "solid", "\n  SOLID")));
        CheckTetrahedron(Import(Replace(Text(Tetrahedron), "vertex 0.000000", "VERTEX\t+0.0E+00")));

        const std::vector<Triangle> first(Tetrahedron.begin(), Tetrahedron.begin() + 2);
        const std::vector<Triangle> second(Tetrahedron.begin() + 2, Tetrahedron.end());
        CheckTetrahedron(Import(Text(first) + Text(second)));
    }

    void MergesNegativeZero() {
        const auto result = Import(Binary({{0, 0, 0, 1, 0, 0, 0, 1, 0}, {-0.0f, 0, 0, 0, 1, 0, -1, 0, 0}}));
        CHECK(result.mesh.vertices.size() == 4);
    }

    void KeepsDegenerateTriangles() {
        // The inspector must be able to report these, so import keeps them.
        const auto result = Import(Binary({{0, 0, 0, 0, 0, 0, 1, 0, 0}}));
        CHECK(result.status == ImportStatus::Ok);
        CHECK(result.mesh.cells.size() == 1);
    }

    void RejectsDamagedFiles() {
        const std::string binary = Binary(Tetrahedron);
        const std::string text = Text(Tetrahedron);

        CheckFails("", "empty");
        CheckFails("hello", "not an STL file");
        CheckFails(binary.substr(0, binary.size() - 60), "should hold 4 triangles but has only 2");
        CheckFails(Binary(Tetrahedron, "solid x").substr(0, 200), "cut short");
        CheckFails(Binary({}), "no triangles");
        CheckFails(Binary({{0, 0, 0, 1, 0, 0, 0, std::numeric_limits<float>::quiet_NaN(), 0}}),
                   "Triangle 1 has an invalid coordinate");

        CheckFails("solid a\nendsolid a\n", "no triangles");
        CheckFails(text.substr(0, text.find("endsolid")), "'endsolid' is missing");
        CheckFails(text.substr(0, text.size() / 2), "cut short");
        CheckFails(Replace(text, "vertex 0.000000", "vertex abc"), "Line 4: expected three numbers");
        CheckFails(Replace(text, "vertex 0.000000", "vertex nan"), "Line 4: expected three numbers");
        CheckFails(Replace(text, "    endloop", "vertex 1 2 3"), "Line 7: a facet has more than 3");
        CheckFails(Replace(text, "vertex 0.000000 0.000000 0.000000", ""), "Line 8: a facet has fewer than 3");
        CheckFails(Replace(text, "outer loop", "banana"), "Line 3: this is not valid STL text");

        const ImportResult missing = meshio::StlImporter().Import("no_such_file.stl");
        CHECK(missing.status == ImportStatus::Failed);
        CHECK(missing.error == "The file could not be opened.");
    }

    void ReportsProgressAndCancels() {
        std::vector<Triangle> many;
        for (int i = 0; i < 20000; ++i) {
            const auto x = static_cast<float>(i);
            many.push_back({x, 0, 0, x + 1, 0, 0, x, 1, 0});
        }
        for (const std::string& content : {Binary(many), Text(many)}) {
            std::vector<double> seen;
            const auto result = Import(content, [&](double f) { seen.push_back(f); return true; });
            CHECK(result.status == ImportStatus::Ok);
            CHECK(result.mesh.cells.size() == many.size());
            CHECK(seen.size() > 4);
            CHECK(!seen.empty() && seen.front() == 0.0 && seen.back() == 1.0);
            for (size_t i = 1; i < seen.size(); ++i) {
                CHECK(seen[i] >= seen[i - 1]);
            }

            int calls = 0;
            const auto cancelled = Import(content, [&](double) { return ++calls < 3; });
            CHECK(cancelled.status == ImportStatus::Cancelled);
            CHECK(cancelled.mesh.Empty());
            CHECK(cancelled.error.empty());
            CHECK(calls == 3);
        }
    }
}

int main() {
    ReadsValidFiles();
    MergesNegativeZero();
    KeepsDegenerateTriangles();
    RejectsDamagedFiles();
    ReportsProgressAndCancels();
    return Finish();
}
