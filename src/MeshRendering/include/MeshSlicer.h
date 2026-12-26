#pragma once
#include <array>
#include <vector>
#include <vtkSmartPointer.h>

#include "Mesh.h"

class vtkPolyData;

namespace meshrendering {
    // Finds the lines where a plane crosses the elements of a mesh. The mesh must stay
    // unchanged and outlive this object.
    class MeshSlicer {
    public:
        explicit MeshSlicer(const meshcore::Mesh& mesh);

        // axis: 0 = X, 1 = Y, 2 = Z. Lines between two elements appear once for each.
        [[nodiscard]] vtkSmartPointer<vtkPolyData> Slice(int axis, double position) const;

    private:
        struct Range {
            float min;
            float max;
        };

        const meshcore::Mesh& mesh_;
        std::array<std::vector<Range>, 3> ranges_; // Per axis, one for each cell.
    };
}
