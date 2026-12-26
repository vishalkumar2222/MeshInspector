#include <utility>
#include <vector>
#include <vtkCell.h>
#include <vtkPolyData.h>

#include "Check.h"
#include "MeshBuilder.h"
#include "VtkMeshAdapter.h"

namespace {
    using meshcore::CellType;
    using meshcore::Vec3;

    // Positive only if every face of a closed surface points outwards.
    double Volume(vtkPolyData* data) {
        double sum = 0.0;
        for (vtkIdType i = 0; i < data->GetNumberOfCells(); ++i) {
            vtkCell* cell = data->GetCell(i);
            const auto point = [&](vtkIdType k) {
                double p[3];
                data->GetPoint(cell->GetPointId(k), p);
                return Vec3(p[0], p[1], p[2]);
            };
            for (vtkIdType k = 1; k + 1 < cell->GetNumberOfPoints(); ++k) {
                sum += meshcore::Dot(point(0), meshcore::Cross(point(k), point(k + 1))) / 6.0;
            }
        }
        return sum;
    }

    void CheckSolids() {
        // Two unit cubes stacked in Z.
        meshcore::Mesh mesh;
        for (int z = 0; z < 3; ++z) {
            for (const auto& [x, y] : {std::pair(0., 0.), std::pair(1., 0.), std::pair(1., 1.), std::pair(0., 1.)}) {
                mesh.vertices.push_back({Vec3(x, y, z)});
            }
        }
        mesh.cells = {{CellType::Hexa, {0, 1, 2, 3, 4, 5, 6, 7}, 1}, {CellType::Hexa, {4, 5, 6, 7, 8, 9, 10, 11}, 2}};
        auto surface = meshrendering::ToPolyData(mesh);
        CHECK(surface->GetNumberOfCells() == 10); // The shared face is inside.
        CHECK(std::abs(Volume(surface) - 2.0) < 1e-12);
        CHECK(std::abs(meshrendering::EnclosedVolume(surface) - 2.0) < 1e-12);

        const auto check = [&mesh](CellType type, std::vector<uint32_t> indices, int faces, double volume) {
            mesh.cells = {{type, std::move(indices), 1}};
            const auto result = meshrendering::ToPolyData(mesh);
            CHECK(result->GetNumberOfCells() == faces);
            CHECK(std::abs(Volume(result) - volume) < 1e-12);
            CHECK(std::abs(meshrendering::EnclosedVolume(result) - volume) < 1e-12);
        };
        check(CellType::Prism, {0, 1, 2, 4, 5, 6}, 5, 0.5);
        check(CellType::Pyramid, {0, 1, 2, 3, 4}, 5, 1.0 / 3.0);
        check(CellType::Tetra, {0, 1, 2, 4}, 4, 1.0 / 6.0);

        // A surface cell beside the solid is kept.
        mesh.cells.push_back({CellType::Quad, {8, 9, 10, 11}, 2});
        CHECK(meshrendering::ToPolyData(mesh)->GetNumberOfCells() == 5);
        CHECK(meshrendering::EnclosedVolume(meshrendering::ToPolyData(mesh)) == 0.0);
    }

    void CheckEnclosedVolume() {
        const auto volume = [](const std::vector<std::vector<uint32_t>>& triangles) {
            meshcore::Mesh mesh;
            for (const auto& p : {Vec3(9, 0, 0), Vec3(10, 0, 0), Vec3(9, 1, 0), Vec3(9, 0, 1)}) {
                mesh.vertices.push_back({p});
            }
            for (const auto& triangle : triangles) {
                mesh.cells.push_back({CellType::Triangle, triangle, 1});
            }
            return meshrendering::EnclosedVolume(meshrendering::ToPolyData(mesh));
        };
        CHECK(std::abs(volume({{0, 2, 1}, {0, 1, 3}, {1, 2, 3}, {0, 3, 2}}) - 1.0 / 6.0) < 1e-12);
        CHECK(std::abs(volume({{0, 1, 2}, {0, 3, 1}, {1, 3, 2}, {0, 2, 3}}) + 1.0 / 6.0) < 1e-12);
        CHECK(volume({{0, 2, 1}, {0, 1, 3}, {1, 2, 3}}) == 0.0);            // A face is missing.
        CHECK(volume({{0, 1, 2}, {0, 1, 3}, {1, 2, 3}, {0, 3, 2}}) == 0.0); // A face is turned around.
        CHECK(volume({}) == 0.0);
    }
}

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
    CheckSolids();
    CheckEnclosedVolume();
    return Finish();
}
