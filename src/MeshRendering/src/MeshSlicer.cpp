#include "MeshSlicer.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vtkCellArray.h>
#include <vtkNew.h>
#include <vtkPoints.h>
#include <vtkPolyData.h>

namespace meshrendering {

    using meshcore::Cell;
    using meshcore::CellType;

    namespace {
        using Point = std::array<double, 3>;
        using Faces = std::vector<std::vector<size_t>>;

        // Corner numbers of each face, in the Nastran point order.
        const Faces& SolidFaces(CellType type) {
            static const Faces tetra = {{0, 1, 2}, {0, 1, 3}, {1, 2, 3}, {2, 0, 3}};
            static const Faces hexa = {{0, 1, 2, 3}, {4, 5, 6, 7}, {0, 1, 5, 4},
                                       {1, 2, 6, 5}, {2, 3, 7, 6}, {3, 0, 4, 7}};
            static const Faces prism = {{0, 1, 2}, {3, 4, 5}, {0, 1, 4, 3}, {1, 2, 5, 4}, {2, 0, 3, 5}};
            static const Faces pyramid = {{0, 1, 2, 3}, {0, 1, 4}, {1, 2, 4}, {2, 3, 4}, {3, 0, 4}};
            static const Faces none;
            switch (type) {
                case CellType::Tetra:   return tetra;
                case CellType::Hexa:    return hexa;
                case CellType::Prism:   return prism;
                case CellType::Pyramid: return pyramid;
                default:                return none;
            }
        }

        bool HasFaces(CellType type) { return type != CellType::Unknown && type != CellType::Line; }

        Point ToPoint(const meshcore::Vec3& p) { return {p.x, p.y, p.z}; }
    }

    MeshSlicer::MeshSlicer(const meshcore::Mesh& mesh) : mesh_(mesh) {
        constexpr float Infinity = std::numeric_limits<float>::infinity();
        for (auto& ranges : ranges_) {
            ranges.reserve(mesh.cells.size());
        }
        for (const Cell& cell : mesh.cells) {
            Point min = {Infinity, Infinity, Infinity};
            Point max = {-Infinity, -Infinity, -Infinity};
            if (HasFaces(cell.type)) {
                for (const auto index : cell.indices) {
                    const Point p = ToPoint(mesh.vertices[index].position);
                    for (size_t axis = 0; axis < 3; ++axis) {
                        min[axis] = std::min(min[axis], p[axis]);
                        max[axis] = std::max(max[axis], p[axis]);
                    }
                }
            }
            for (size_t axis = 0; axis < 3; ++axis) {
                // Rounded outwards, so that no crossed cell is missed.
                ranges_[axis].push_back({std::nextafter(static_cast<float>(min[axis]), -Infinity),
                                         std::nextafter(static_cast<float>(max[axis]), Infinity)});
            }
        }
    }

    vtkSmartPointer<vtkPolyData> MeshSlicer::Slice(int axis, double position) const {
        vtkNew<vtkPoints> points;
        points->SetDataTypeToDouble();
        vtkNew<vtkCellArray> lines;

        // A point on the plane counts as above it. A plane between two layers of elements
        // therefore cuts only the lower one.
        std::vector<Point> corners;
        const auto cutFace = [&](size_t count, const auto& corner) {
            std::array<vtkIdType, 2> line{};
            size_t found = 0;
            for (size_t i = 0; i < count; ++i) {
                const Point& a = corners[corner(i)];
                const Point& b = corners[corner((i + 1) % count)];
                if ((a[axis] >= position) == (b[axis] >= position)) {
                    continue;
                }
                const double t = (position - a[axis]) / (b[axis] - a[axis]);
                Point p;
                for (size_t k = 0; k < 3; ++k) {
                    p[k] = a[k] + t * (b[k] - a[k]);
                }
                p[axis] = position;
                line[found++] = points->InsertNextPoint(p.data());
                if (found == 2) { // A bent face can be crossed twice.
                    lines->InsertNextCell(2, line.data());
                    found = 0;
                }
            }
        };

        const auto& ranges = ranges_[axis];
        for (size_t c = 0; c < ranges.size(); ++c) {
            if (position < ranges[c].min || position > ranges[c].max) {
                continue;
            }
            const Cell& cell = mesh_.cells[c];
            corners.clear();
            for (const auto index : cell.indices) {
                corners.push_back(ToPoint(mesh_.vertices[index].position));
            }
            if (meshcore::IsSolid(cell.type)) {
                for (const auto& face : SolidFaces(cell.type)) {
                    cutFace(face.size(), [&face](size_t i) { return face[i]; });
                }
            } else {
                cutFace(corners.size(), [](size_t i) { return i; });
            }
        }

        auto data = vtkSmartPointer<vtkPolyData>::New();
        data->SetPoints(points);
        data->SetLines(lines);
        return data;
    }
}
