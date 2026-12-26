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
        void ShowMesh(vtkPolyData* surface, double enclosedVolume);
        // Turns the camera and fits the mesh in the view.
        void SetViewDirection(ViewDirection direction);
        // Also applies to meshes shown later.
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

        vtkNew<vtkGenericOpenGLRenderWindow> renderWindow_;
        vtkNew<vtkRenderer> renderer_;
        vtkNew<vtkPolyDataMapper> meshMapper_;
        vtkNew<vtkActor> meshActor_;
        std::array<vtkNew<vtkPlane>, 3> clipPlanes_;
        std::array<bool, 3> clipped_{}; // Which planes the mapper uses.
        bool fillCut_ = true;
        double enclosedVolume_ = 0.0;
        std::string insideFace_; // gl_FrontFacing seen from inside; empty when not filling.
        vtkNew<vtkOrientationMarkerWidget> axes_;
        QVTKOpenGLNativeWidget* view_ = nullptr;
        ViewDirection direction_ = ViewDirection::Isometric;
    };
}
