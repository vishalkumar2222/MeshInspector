#pragma once
#include <QMainWindow>
#include <vtkNew.h>

class QVTKOpenGLNativeWidget;
class vtkGenericOpenGLRenderWindow;
class vtkRenderer;

namespace meshui {
    class MainWindow : public QMainWindow {
        Q_OBJECT
    public:
        explicit MainWindow(QWidget* parent = nullptr);
        ~MainWindow() override;

    private:
        void AddPlaceholderScene();

        vtkNew<vtkGenericOpenGLRenderWindow> renderWindow_;
        vtkNew<vtkRenderer> renderer_;
        QVTKOpenGLNativeWidget* view_ = nullptr;
    };
}
