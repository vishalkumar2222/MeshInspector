#pragma once
#include <array>
#include <string>
#include <vtkNew.h>

class QVTKOpenGLNativeWidget;
class QWidget;
class vtkActor;
class vtkGenericOpenGLRenderWindow;
class vtkOrientationMarkerWidget;
class vtkPlane;
class vtkPolyData;
class vtkPolyDataMapper;
class vtkRenderer;

namespace meshrendering {
    class MeshSlicer;
}

namespace meshui {
    // Where the mesh is seen from. Z is up, the front faces -Y and the right side +X.
    enum class ViewDirection { Isometric, Front, Right, Top };

    // Draws the mesh and the axes. Everything VTK needs stays in here; the window
    // only places Widget() in its layout.
    class MeshRenderer {
    public:
        // The parent owns the widget and must outlive this object.
        explicit MeshRenderer(QWidget* parent);
        ~MeshRenderer();
        MeshRenderer(const MeshRenderer&) = delete;
        MeshRenderer& operator=(const MeshRenderer&) = delete;

        [[nodiscard]] QWidget* Widget() const;
        // Replaces the shown mesh and fits it in the view, seen from the last set direction.
        // enclosedVolume is zero if the surface is not closed; its cuts are then not filled.
        // The slicer finds the element edges on filled cuts. It may be null, and must stay
        // valid until the next mesh is shown.
        void ShowMesh(vtkPolyData* surface, double enclosedVolume, const meshrendering::MeshSlicer* slicer);
        // Turns the camera and fits the mesh in the view.
        void SetViewDirection(ViewDirection direction);
        // On the surface and on filled cuts. Also applies to meshes shown later.
        void SetEdgesVisible(bool visible);
        // Hides the mesh above the position on an axis (0 = X, 1 = Y, 2 = Z), or below
        // it if flipped. The GPU does the cutting; the mesh itself does not change.
        void SetClipPlane(int axis, bool enabled, double position, bool flipped);
        // Makes clipped meshes look solid instead of hollow.
        void SetCutFilled(bool filled);

    private:
        void AddAxes();
        void AddMeshActor();
        void ResetView();
        void UpdateFill();
        void AddCutEdges();
        void UpdateCutEdges(int axis);
        void UpdateCutEdges();
        void HideCutEdgesFacingAway();

        vtkNew<vtkGenericOpenGLRenderWindow> renderWindow_;
        vtkNew<vtkRenderer> renderer_;
        vtkNew<vtkPolyDataMapper> meshMapper_;
        vtkNew<vtkActor> meshActor_;
        std::array<vtkNew<vtkPlane>, 3> clipPlanes_;
        std::array<bool, 3> clipped_{}; // Which planes the mapper uses.
        std::array<double, 3> clipPositions_{};
        std::array<vtkNew<vtkPolyDataMapper>, 3> cutEdgeMappers_; // One for each clip plane.
        std::array<vtkNew<vtkActor>, 3> cutEdgeActors_;
        const meshrendering::MeshSlicer* slicer_ = nullptr;
        bool showEdges_ = true;
        bool fillCut_ = true;
        double enclosedVolume_ = 0.0;
        std::string insideFace_; // gl_FrontFacing seen from inside; empty when not filling.
        vtkNew<vtkOrientationMarkerWidget> axes_;
        QVTKOpenGLNativeWidget* view_ = nullptr;
        ViewDirection direction_ = ViewDirection::Isometric;
    };
}
