#include "Check.h"
#include "MeshBuilder.h"
#include "MeshFacts.h"

int main() {
    // Two triangles forming a 4 x 1 rectangle.
    meshcore::MeshBuilder sheet;
    sheet.AddVertex({0, 0, 2});
    sheet.AddVertex({4, 0, 2});
    sheet.AddVertex({4, 1, 2});
    sheet.AddVertex({0, 1, 2});
    sheet.AddTriangle(0, 1, 2);
    sheet.AddTriangle(0, 2, 3);

    const auto facts = meshanalysis::ComputeMeshFacts(sheet.GetMesh());
    CHECK(facts.statistics.vertexCount == 4);
    CHECK(facts.statistics.cellCount == 2);
    CHECK(facts.statistics.totalEdgeCount == 5);
    CHECK(facts.boundaryEdgeCount == 4);
    CHECK(std::abs(facts.maxAspectRatio - std::sqrt(17.0)) < 1e-12);
    const auto size = facts.statistics.Extents();
    CHECK(size.x == 4 && size.y == 1 && size.z == 0);

    // Closing the sheet with a second layer over it leaves no boundary.
    sheet.AddTriangle(0, 2, 1);
    sheet.AddTriangle(0, 3, 2);
    const auto closed = meshanalysis::ComputeMeshFacts(sheet.GetMesh());
    CHECK(closed.boundaryEdgeCount == 0);
    CHECK(closed.statistics.totalEdgeCount == 5);

    // Edge and quality values do not apply to solids.
    auto solid = sheet.Move();
    solid.cells.push_back({meshcore::CellType::Tetra, {0, 1, 2, 3}, 4});
    const auto solidFacts = meshanalysis::ComputeMeshFacts(solid);
    CHECK(!closed.hasSolidCells && solidFacts.hasSolidCells);
    CHECK(solidFacts.statistics.cellCount == 5 && solidFacts.boundaryEdgeCount == 0);
    return Finish();
}
