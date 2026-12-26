#include "MainWindow.h"

#include <QVTKOpenGLNativeWidget.h>
#include <vtkActor.h>
#include <vtkCubeSource.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>

namespace meshui {

    MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
        setWindowTitle("Mesh Inspector");
        resize(1200, 800);

        view_ = new QVTKOpenGLNativeWidget(this);
        view_->setRenderWindow(renderWindow_);
        setCentralWidget(view_);

        renderer_->SetBackground(0.16, 0.18, 0.21);
        renderWindow_->AddRenderer(renderer_);

        AddPlaceholderScene();
    }

    MainWindow::~MainWindow() = default;

    // Shows that Qt and VTK work together; replace once meshes can be loaded.
    void MainWindow::AddPlaceholderScene() {
        vtkNew<vtkCubeSource> cube;
        vtkNew<vtkPolyDataMapper> mapper;
        mapper->SetInputConnection(cube->GetOutputPort());

        vtkNew<vtkActor> actor;
        actor->SetMapper(mapper);
        actor->GetProperty()->SetColor(0.45, 0.65, 0.85);
        actor->RotateX(25.0);
        actor->RotateY(35.0);

        renderer_->AddActor(actor);
        renderer_->ResetCamera();
    }
}
