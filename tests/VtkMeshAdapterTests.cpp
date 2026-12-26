#include <vtkCell.h>
#include <vtkPolyData.h>

#include "Check.h"
#include "MeshBuilder.h"
#include "VtkMeshAdapter.h"

int main() {
    meshcore::MeshBuilder builder;
    builder.AddVertex({0, 0, 0});
    builder.AddVertex({1, 0, 0});
    builder.AddVertex({1, 1, 0});
    builder.AddVertex({0, 1, 0.1});
    builder.AddTriangle(0, 1, 2);
    builder.AddQuad(3, 2, 1, 0);
    auto mesh = builder.Move();
    mesh.cells.push_back({meshcore::CellType::Line, {0, 2}, 2});
    mesh.cells.push_back({meshcore::CellType::Tetra, {0, 1, 2, 3}, 3});

    const auto data = meshrendering::ToPolyData(mesh);
    CHECK(data->GetNumberOfPoints() == 4);
    CHECK(data->GetNumberOfPolys() == 2);
    CHECK(data->GetNumberOfLines() == 1);
    CHECK(data->GetPoint(3)[2] == 0.1);

    // vtkPolyData numbers lines before polygons.
    CHECK(data->GetCell(1)->GetNumberOfPoints() == 3);
    CHECK(data->GetCell(1)->GetPointId(2) == 2);
    CHECK(data->GetCell(2)->GetNumberOfPoints() == 4);
    CHECK(data->GetCell(2)->GetPointId(0) == 3);

    CHECK(meshrendering::ToPolyData({})->GetNumberOfCells() == 0);
    return Finish();
}
