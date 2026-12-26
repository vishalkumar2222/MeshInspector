#include "MainWindow.h"

#include <QButtonGroup>
#include <QFile>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QVTKOpenGLNativeWidget.h>
#include <vtkActor.h>
#include <vtkAxesActor.h>
#include <vtkCamera.h>
#include <vtkCaptionActor2D.h>
#include <vtkCubeSource.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkOrientationMarkerWidget.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkTextProperty.h>

#include "MeshInspectorPanel.h"

namespace meshui {

    MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
        setWindowTitle("Mesh Inspector");
        setWindowIcon(QIcon(":/icons/logo.svg"));
        resize(1440, 900);
        setMinimumSize(900, 600);

        QFile style(":/style.qss");
        if (style.open(QIODevice::ReadOnly)) {
            setStyleSheet(QString::fromUtf8(style.readAll()));
        }

        view_ = new QVTKOpenGLNativeWidget;
        view_->setRenderWindow(renderWindow_);
        auto* overlay = new QVBoxLayout(view_);
        overlay->setContentsMargins(20, 20, 20, 20);
        overlay->addWidget(CreateViewBar(), 0, Qt::AlignTop | Qt::AlignHCenter);

        panel_ = new MeshInspectorPanel;

        auto* body = new QHBoxLayout;
        body->setSpacing(0);
        body->addWidget(view_, 1);
        body->addWidget(panel_);

        auto* central = new QWidget;
        auto* layout = new QVBoxLayout(central);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);
        layout->addWidget(CreateHeader());
        layout->addLayout(body, 1);
        setCentralWidget(central);

        renderer_->SetBackground(0.902, 0.918, 0.937); // #e6eaef
        renderWindow_->AddRenderer(renderer_);

        AddPlaceholderScene();
        AddAxes();
        view_->setFocus();
    }

    MainWindow::~MainWindow() = default;

    QWidget* MainWindow::CreateHeader() {
        auto* logo = new QLabel;
        logo->setPixmap(QIcon(":/icons/logo.svg").pixmap(QSize(26, 26), devicePixelRatioF()));
        auto* title = new QLabel(tr("Mesh Inspector"));
        title->setObjectName("appTitle");
        auto* meshName = new QLabel(tr("No mesh loaded"));
        meshName->setObjectName("meshName");

        auto* open = new QPushButton(QIcon(":/icons/open.svg"), tr("Open mesh"));
        open->setObjectName("openButton");
        open->setIconSize({22, 16});
        open->setFocusPolicy(Qt::TabFocus);

        auto* header = new QFrame;
        header->setObjectName("header");
        auto* layout = new QHBoxLayout(header);
        layout->setContentsMargins(20, 10, 20, 10);
        layout->setSpacing(10);
        layout->addWidget(logo);
        layout->addWidget(title);
        layout->addSpacing(18);
        layout->addWidget(meshName, 1);
        layout->addWidget(open);
        return header;
    }

    QWidget* MainWindow::CreateViewBar() {
        auto* bar = new QFrame;
        bar->setObjectName("viewBar");
        bar->setAttribute(Qt::WA_NoMousePropagation); // Clicks here must not rotate the view.
        auto* layout = new QHBoxLayout(bar);
        layout->setContentsMargins(4, 4, 4, 4);
        layout->setSpacing(4);

        auto* group = new QButtonGroup(bar);
        for (const QString& name : {tr("Isometric"), tr("Front"), tr("Right"), tr("Top")}) {
            auto* button = new QPushButton(name);
            button->setCheckable(true);
            button->setFocusPolicy(Qt::TabFocus);
            group->addButton(button);
            layout->addWidget(button);
        }
        group->buttons().first()->setChecked(true);
        return bar;
    }

    void MainWindow::AddAxes() {
        vtkNew<vtkAxesActor> axes;
        axes->SetCylinderRadius(0.03);
        axes->SetConeRadius(0.0);
        axes->SetShaftTypeToCylinder();
        for (auto* shaft : {axes->GetXAxisShaftProperty(), axes->GetYAxisShaftProperty(),
                            axes->GetZAxisShaftProperty()}) {
            shaft->SetColor(0.106, 0.125, 0.161); // #1b2029
        }
        for (auto* caption : {axes->GetXAxisCaptionActor2D(), axes->GetYAxisCaptionActor2D(),
                              axes->GetZAxisCaptionActor2D()}) {
            auto* text = caption->GetCaptionTextProperty();
            text->SetColor(0.106, 0.125, 0.161);
            text->ItalicOff();
            text->ShadowOff();
            text->BoldOn();
        }

        axes_->SetOrientationMarker(axes);
        axes_->SetInteractor(renderWindow_->GetInteractor());
        axes_->SetViewport(0.0, 0.76, 0.14, 0.94);
        axes_->EnabledOn();
        axes_->InteractiveOff();
    }

    // Shows that Qt and VTK work together; replace once meshes can be loaded.
    void MainWindow::AddPlaceholderScene() {
        vtkNew<vtkCubeSource> cube;
        vtkNew<vtkPolyDataMapper> mapper;
        mapper->SetInputConnection(cube->GetOutputPort());

        vtkNew<vtkActor> actor;
        actor->SetMapper(mapper);
        actor->GetProperty()->SetColor(0.78, 0.82, 0.87);
        actor->GetProperty()->SetAmbient(0.35);
        actor->GetProperty()->SetEdgeColor(0.365, 0.408, 0.471);
        actor->GetProperty()->EdgeVisibilityOn();
        renderer_->AddActor(actor);

        // Isometric view with Z up, as in the design.
        auto* camera = renderer_->GetActiveCamera();
        camera->SetPosition(0.72, 0.51, 0.47);
        camera->SetFocalPoint(0.0, 0.0, 0.0);
        camera->SetViewUp(0.0, 0.0, 1.0);
        renderer_->ResetCamera();
        camera->Zoom(0.8);
    }
}
