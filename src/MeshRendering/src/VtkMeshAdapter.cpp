#include "VtkMeshAdapter.h"

#include <vtkCellArray.h>
#include <vtkNew.h>
#include <vtkPoints.h>
#include <vtkPolyData.h>

namespace meshrendering {

    vtkSmartPointer<vtkPolyData> ToPolyData(const meshcore::Mesh& mesh) {
        using meshcore::CellType;

        vtkNew<vtkPoints> points;
        points->SetDataTypeToDouble();
        points->SetNumberOfPoints(static_cast<vtkIdType>(mesh.vertices.size()));
        for (size_t i = 0; i < mesh.vertices.size(); ++i) {
            const auto& p = mesh.vertices[i].position;
            points->SetPoint(static_cast<vtkIdType>(i), p.x, p.y, p.z);
        }

        vtkNew<vtkCellArray> polys;
        vtkNew<vtkCellArray> lines;
        polys->AllocateEstimate(static_cast<vtkIdType>(mesh.cells.size()), 3);
        for (const auto& cell : mesh.cells) {
            const bool isSurface = cell.type == CellType::Triangle || cell.type == CellType::Quad ||
                                   cell.type == CellType::Polygon;
            if (!isSurface && cell.type != CellType::Line) {
                continue;
            }
            vtkCellArray* target = isSurface ? polys.Get() : lines.Get();
            target->InsertNextCell(static_cast<int>(cell.indices.size()));
            for (const auto index : cell.indices) {
                target->InsertCellPoint(static_cast<vtkIdType>(index));
            }
        }

        auto data = vtkSmartPointer<vtkPolyData>::New();
        data->SetPoints(points);
        data->SetPolys(polys);
        data->SetLines(lines);
        return data;
    }
}
