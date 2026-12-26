#include <cmath>
#include <utility>
#include <vector>
#include <vtkCell.h>
#include <vtkPolyData.h>

#include "Check.h"
#include "MeshSlicer.h"

namespace {
    using meshcore::CellType;
    using meshcore::Vec3;

    struct Lines {
        vtkIdType count = 0;
        double length = 0.0;
        bool onPlane = true;
    };

    Lines Slice(const meshcore::Mesh& mesh, int axis, double position) {
        const auto data = meshrendering::MeshSlicer(mesh).Slice(axis, position);
        Lines lines;
        lines.count = data->GetNumberOfLines();
        for (vtkIdType i = 0; i < data->GetNumberOfCells(); ++i) {
            double a[3];
            double b[3];
            data->GetPoint(data->GetCell(i)->GetPointId(0), a);
            data->GetPoint(data->GetCell(i)->GetPointId(1), b);
            lines.length += std::hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]);
            lines.onPlane = lines.onPlane && a[axis] == position && b[axis] == position;
        }
        return lines;
    }

    bool Matches(const Lines& lines, vtkIdType count, double length) {
        return lines.count == count && lines.onPlane && std::abs(lines.length - length) < 1e-12;
    }
}

int main() {
    // Two unit cubes stacked in Z.
    meshcore::Mesh mesh;
    for (int z = 0; z < 3; ++z) {
        for (const auto& [x, y] : {std::pair(0., 0.), std::pair(1., 0.), std::pair(1., 1.), std::pair(0., 1.)}) {
            mesh.vertices.push_back({Vec3(x, y, z)});
        }
    }
    mesh.cells = {{CellType::Hexa, {0, 1, 2, 3, 4, 5, 6, 7}, 1}, {CellType::Hexa, {4, 5, 6, 7, 8, 9, 10, 11}, 2}};
    CHECK(Matches(Slice(mesh, 2, 0.5), 4, 4.0));
    CHECK(Matches(Slice(mesh, 2, 1.0), 4, 4.0)); // Between the cubes: one outline, not two.
    CHECK(Matches(Slice(mesh, 0, 0.25), 8, 8.0));
    CHECK(Matches(Slice(mesh, 1, 0.25), 8, 8.0));
    CHECK(Slice(mesh, 2, 2.5).count == 0);
    CHECK(Slice(mesh, 2, -0.5).count == 0);

    const auto check = [&mesh](CellType type, std::vector<uint32_t> indices, vtkIdType count, double length) {
        mesh.cells = {{type, std::move(indices), 1}};
        CHECK(Matches(Slice(mesh, 2, 0.5), count, length));
    };
    const double diagonal = std::sqrt(2.0);
    check(CellType::Prism, {0, 1, 2, 4, 5, 6}, 3, 2.0 + diagonal);
    check(CellType::Pyramid, {0, 1, 2, 3, 4}, 4, 2.0);
    check(CellType::Tetra, {0, 1, 2, 4}, 3, 1.0 + diagonal / 2.0);
    check(CellType::Quad, {0, 1, 5, 4}, 1, 1.0);
    check(CellType::Triangle, {0, 1, 4}, 1, 0.5);
    check(CellType::Line, {0, 4}, 0, 0.0);

    CHECK(Slice({}, 0, 0.0).count == 0);
    return Finish();
}
