#include "MainWindow.h"

#include <QButtonGroup>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QVTKOpenGLNativeWidget.h>
#include <vtkActor.h>
#include <vtkAxesActor.h>
#include <vtkCamera.h>
#include <vtkCaptionActor2D.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkOrientationMarkerWidget.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkTextProperty.h>

#include "ImportBar.h"
#include "MeshInspectorController.h"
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

        importBar_ = new ImportBar;
        controller_ = new MeshInspectorController(this);

        auto* body = new QHBoxLayout;
        body->setSpacing(0);
        body->addWidget(view_, 1);
        body->addWidget(panel_);

        auto* central = new QWidget;
        auto* layout = new QVBoxLayout(central);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);
        layout->addWidget(CreateHeader());
        layout->addWidget(importBar_);
        layout->addLayout(body, 1);
        setCentralWidget(central);

        renderer_->SetBackground(0.902, 0.918, 0.937); // #e6eaef
        renderWindow_->AddRenderer(renderer_);

        ConnectImport();
        AddMeshActor();
        AddAxes();
        view_->setFocus();
    }

    MainWindow::~MainWindow() = default;

    QWidget* MainWindow::CreateHeader() {
        auto* logo = new QLabel;
        logo->setPixmap(QIcon(":/icons/logo.svg").pixmap(QSize(26, 26), devicePixelRatioF()));
        auto* title = new QLabel(tr("Mesh Inspector"));
        title->setObjectName("appTitle");
        meshName_ = new QLabel(tr("No mesh loaded"));
        meshName_->setObjectName("meshName");
        meshName_->setTextFormat(Qt::PlainText);

        open_ = new QPushButton(QIcon(":/icons/open.svg"), tr("Open mesh"));
        open_->setObjectName("openButton");
        open_->setIconSize({22, 16});
        open_->setFocusPolicy(Qt::TabFocus);
        connect(open_, &QPushButton::clicked, this, &MainWindow::ChooseMesh);

        auto* header = new QFrame;
        header->setObjectName("header");
        auto* layout = new QHBoxLayout(header);
        layout->setContentsMargins(20, 10, 20, 10);
        layout->setSpacing(10);
        layout->addWidget(logo);
        layout->addWidget(title);
        layout->addSpacing(18);
        layout->addWidget(meshName_, 1);
        layout->addWidget(open_);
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

    void MainWindow::ConnectImport() {
        using Controller = MeshInspectorController;
        const auto finish = [this] {
            importBar_->Finish();
            open_->setEnabled(true);
        };

        connect(importBar_, &ImportBar::CancelClicked, controller_, &Controller::CancelImport);
        connect(controller_, &Controller::ImportProgress, importBar_, &ImportBar::SetPercent);
        connect(controller_, &Controller::AnalysisStarted, importBar_, &ImportBar::ShowAnalysing);
        connect(controller_, &Controller::ImportStarted, this, [this](const QString& fileName) {
            open_->setEnabled(false);
            importBar_->Start(fileName);
        });
        connect(controller_, &Controller::ImportCancelled, this, finish);

        connect(controller_, &Controller::MeshLoaded, this, [this, finish](const QString& fileName) {
            finish();
            meshName_->setText(fileName);
            panel_->ShowFacts(controller_->Opened()->facts);
            ShowMesh(controller_->Opened()->surface);

            const QStringList& warnings = controller_->Opened()->warnings;
            if (!warnings.isEmpty()) {
                ShowMessage(QMessageBox::Information, tr("%1 was opened, but not everything is shown.").arg(fileName),
                            warnings.join("\n\n"));
            }
        });

        connect(controller_, &Controller::ImportFailed, this,
                [this, finish](const QString& fileName, const QString& reason) {
                    finish();
                    ShowMessage(QMessageBox::Warning, tr("%1 could not be opened.").arg(fileName), reason);
                });
    }

    void MainWindow::ShowMessage(int icon, const QString& text, const QString& details) {
        auto* message = new QMessageBox(static_cast<QMessageBox::Icon>(icon), tr("Open mesh"), text,
                                        QMessageBox::Ok, this);
        message->setTextFormat(Qt::PlainText);
        message->setInformativeText(details);
        message->setAttribute(Qt::WA_DeleteOnClose);
        message->open();
    }

    void MainWindow::ChooseMesh() {
        const QString path = QFileDialog::getOpenFileName(
            this, tr("Open mesh"), {},
            tr("Mesh files (*.stl *.nas *.bdf *.dat);;STL files (*.stl);;Nastran files (*.nas *.bdf *.dat)"));
        if (!path.isEmpty()) {
            controller_->OpenMesh(path);
        }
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

    void MainWindow::AddMeshActor() {
        vtkNew<vtkPolyData> empty;
        meshMapper_->SetInputData(empty);

        vtkNew<vtkActor> actor;
        actor->SetMapper(meshMapper_);
        actor->GetProperty()->SetColor(0.78, 0.82, 0.87);
        actor->GetProperty()->SetAmbient(0.35);
        actor->GetProperty()->SetDiffuse(0.65);
        actor->GetProperty()->SetEdgeColor(0.365, 0.408, 0.471);
        actor->GetProperty()->EdgeVisibilityOn();
        renderer_->AddActor(actor);
        SetIsometricView();
    }

    void MainWindow::ShowMesh(vtkPolyData* surface) {
        meshMapper_->SetInputData(surface);
        SetIsometricView();
        renderWindow_->Render();
    }

    // Looks at the whole mesh from the front right, with Z up.
    void MainWindow::SetIsometricView() {
        auto* camera = renderer_->GetActiveCamera();
        camera->SetPosition(0.72, 0.51, 0.47);
        camera->SetFocalPoint(0.0, 0.0, 0.0);
        camera->SetViewUp(0.0, 0.0, 1.0);
        renderer_->ResetCamera();
    }
}
