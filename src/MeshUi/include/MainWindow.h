#pragma once
#include <QMainWindow>
#include <vtkNew.h>

class QVTKOpenGLNativeWidget;
class vtkGenericOpenGLRenderWindow;
class vtkOrientationMarkerWidget;
class vtkRenderer;

namespace meshui {
    class MeshInspectorPanel;

    class MainWindow : public QMainWindow {
        Q_OBJECT
    public:
        explicit MainWindow(QWidget* parent = nullptr);
        ~MainWindow() override;

    private:
        QWidget* CreateHeader();
        QWidget* CreateViewBar();
        void AddAxes();
        void AddPlaceholderScene();

        vtkNew<vtkGenericOpenGLRenderWindow> renderWindow_;
        vtkNew<vtkRenderer> renderer_;
        vtkNew<vtkOrientationMarkerWidget> axes_;
        QVTKOpenGLNativeWidget* view_ = nullptr;
        MeshInspectorPanel* panel_ = nullptr;
    };
}
