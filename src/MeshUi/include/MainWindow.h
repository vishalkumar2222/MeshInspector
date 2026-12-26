#pragma once
#include <QMainWindow>
#include <vtkNew.h>

class QLabel;
class QPushButton;
class QVTKOpenGLNativeWidget;
class vtkGenericOpenGLRenderWindow;
class vtkOrientationMarkerWidget;
class vtkPolyData;
class vtkPolyDataMapper;
class vtkRenderer;

namespace meshui {
    class ImportBar;
    class MeshInspectorController;
    class MeshInspectorPanel;

    class MainWindow : public QMainWindow {
        Q_OBJECT
    public:
        explicit MainWindow(QWidget* parent = nullptr);
        ~MainWindow() override;

    private:
        QWidget* CreateHeader();
        QWidget* CreateViewBar();
        void ConnectImport();
        void ChooseMesh();
        void ShowMessage(int icon, const QString& text, const QString& details);
        void AddAxes();
        void AddMeshActor();
        void ShowMesh(vtkPolyData* surface);
        void SetIsometricView();

        vtkNew<vtkGenericOpenGLRenderWindow> renderWindow_;
        vtkNew<vtkRenderer> renderer_;
        vtkNew<vtkPolyDataMapper> meshMapper_;
        vtkNew<vtkOrientationMarkerWidget> axes_;
        QVTKOpenGLNativeWidget* view_ = nullptr;
        MeshInspectorPanel* panel_ = nullptr;
        QLabel* meshName_ = nullptr;
        QPushButton* open_ = nullptr;
        ImportBar* importBar_ = nullptr;
        MeshInspectorController* controller_ = nullptr;
    };
}
