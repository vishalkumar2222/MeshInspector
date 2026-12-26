#include "VtkMeshAdapter.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>
#include <vtkCellArray.h>
#include <vtkCellArrayIterator.h>
#include <vtkCellType.h>
#include <vtkGeometryFilter.h>
#include <vtkNew.h>
#include <vtkPoints.h>
#include <vtkPolyData.h>
#include <vtkUnstructuredGrid.h>

namespace meshrendering {

    using meshcore::Cell;
    using meshcore::CellType;
    using meshcore::Mesh;

    namespace {
        vtkSmartPointer<vtkPoints> ToPoints(const Mesh& mesh) {
            auto points = vtkSmartPointer<vtkPoints>::New();
            points->SetDataTypeToDouble();
            points->SetNumberOfPoints(static_cast<vtkIdType>(mesh.vertices.size()));
            for (size_t i = 0; i < mesh.vertices.size(); ++i) {
                const auto& p = mesh.vertices[i].position;
                points->SetPoint(static_cast<vtkIdType>(i), p.x, p.y, p.z);
            }
            return points;
        }

        int ToVtkType(CellType type) {
            switch (type) {
                case CellType::Line:     return VTK_LINE;
                case CellType::Triangle: return VTK_TRIANGLE;
                case CellType::Quad:     return VTK_QUAD;
                case CellType::Polygon:  return VTK_POLYGON;
                case CellType::Tetra:    return VTK_TETRA;
                case CellType::Hexa:     return VTK_HEXAHEDRON;
                case CellType::Prism:    return VTK_WEDGE;
                case CellType::Pyramid:  return VTK_PYRAMID;
                default:                 return VTK_EMPTY_CELL;
            }
        }

        vtkSmartPointer<vtkPolyData> SurfaceCells(const Mesh& mesh) {
            vtkNew<vtkCellArray> polys;
            vtkNew<vtkCellArray> lines;
            polys->AllocateEstimate(static_cast<vtkIdType>(mesh.cells.size()), 3);
            for (const Cell& cell : mesh.cells) {
                if (cell.type == CellType::Unknown) {
                    continue;
                }
                vtkCellArray* target = cell.type == CellType::Line ? lines.Get() : polys.Get();
                target->InsertNextCell(static_cast<int>(cell.indices.size()));
                for (const auto index : cell.indices) {
                    target->InsertCellPoint(static_cast<vtkIdType>(index));
                }
            }

            auto data = vtkSmartPointer<vtkPolyData>::New();
            data->SetPoints(ToPoints(mesh));
            data->SetPolys(polys);
            data->SetLines(lines);
            return data;
        }

        // Also handles meshes that mix solids with lines and surface cells.
        vtkSmartPointer<vtkPolyData> OuterSurface(const Mesh& mesh) {
            vtkNew<vtkUnstructuredGrid> grid;
            grid->SetPoints(ToPoints(mesh));
            grid->Allocate(static_cast<vtkIdType>(mesh.cells.size()));
            std::vector<vtkIdType> ids;
            for (const Cell& cell : mesh.cells) {
                const int type = ToVtkType(cell.type);
                if (type == VTK_EMPTY_CELL) {
                    continue;
                }
                ids.assign(cell.indices.begin(), cell.indices.end());
                grid->InsertNextCell(type, static_cast<vtkIdType>(ids.size()), ids.data());
            }

            vtkNew<vtkGeometryFilter> filter;
            filter->SetInputData(grid);
            filter->Update();
            auto data = vtkSmartPointer<vtkPolyData>::New();
            data->ShallowCopy(filter->GetOutput());
            return data;
        }

        // The splitmix64 mixing function.
        uint64_t Mix(uint64_t x) {
            x += 0x9e3779b97f4a7c15u;
            x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9u;
            x = (x ^ (x >> 27)) * 0x94d049bb133111ebu;
            return x ^ (x >> 31);
        }

        // Opposite for the two directions of an edge.
        uint64_t EdgeHash(vtkIdType from, vtkIdType to) {
            const auto [low, high] = std::minmax(from, to);
            const uint64_t hash = Mix(Mix(static_cast<uint64_t>(low)) + static_cast<uint64_t>(high));
            return from < to ? hash : 0 - hash;
        }
    }

    vtkSmartPointer<vtkPolyData> ToPolyData(const Mesh& mesh) {
        const bool hasSolids = std::any_of(mesh.cells.begin(), mesh.cells.end(),
                                           [](const Cell& cell) { return meshcore::IsSolid(cell.type); });
        return hasSolids ? OuterSurface(mesh) : SurfaceCells(mesh);
    }

    double EnclosedVolume(vtkPolyData* surface) {
        // In a closed surface every edge is used equally often in both directions, so
        // the hashes cancel out. This avoids a table of all edges.
        uint64_t edges = 0;
        double volume = 0.0;
        std::array<double, 3> origin{}; // Near the mesh, to keep precision.
        if (surface->GetNumberOfPoints() > 0) {
            surface->GetPoint(0, origin.data());
        }
        const auto point = [&](vtkIdType id) {
            std::array<double, 3> p{};
            surface->GetPoint(id, p.data());
            return meshcore::Vec3(p[0] - origin[0], p[1] - origin[1], p[2] - origin[2]);
        };

        const auto faces = vtk::TakeSmartPointer(surface->GetPolys()->NewIterator());
        for (faces->GoToFirstCell(); !faces->IsDoneWithTraversal(); faces->GoToNextCell()) {
            vtkIdType count = 0;
            const vtkIdType* ids = nullptr;
            faces->GetCurrentCell(count, ids);
            if (count < 3) {
                continue;
            }
            for (vtkIdType i = 0; i < count; ++i) {
                const vtkIdType next = ids[(i + 1) % count];
                if (ids[i] != next) {
                    edges += EdgeHash(ids[i], next);
                }
            }
            const auto first = point(ids[0]);
            auto previous = point(ids[1]);
            for (vtkIdType i = 2; i < count; ++i) {
                const auto current = point(ids[i]);
                volume += meshcore::Dot(first, meshcore::Cross(previous, current)) / 6.0;
                previous = current;
            }
        }
        return edges == 0 ? volume : 0.0;
    }
}
