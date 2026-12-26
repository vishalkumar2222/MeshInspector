#pragma once
#include <vtkNew.h>

class QVTKOpenGLNativeWidget;
class QWidget;
class vtkActor;
class vtkGenericOpenGLRenderWindow;
class vtkOrientationMarkerWidget;
class vtkPolyData;
class vtkPolyDataMapper;
class vtkRenderer;

namespace meshui {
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
        // Replaces the shown mesh and fits it in the view.
        void ShowMesh(vtkPolyData* surface);
        // Also applies to meshes shown later.
        void SetEdgesVisible(bool visible);

    private:
        void AddAxes();
        void AddMeshActor();
        void SetIsometricView();

        vtkNew<vtkGenericOpenGLRenderWindow> renderWindow_;
        vtkNew<vtkRenderer> renderer_;
        vtkNew<vtkPolyDataMapper> meshMapper_;
        vtkNew<vtkActor> meshActor_;
        vtkNew<vtkOrientationMarkerWidget> axes_;
        QVTKOpenGLNativeWidget* view_ = nullptr;
    };
}
