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
#include <utility>

#include "ClipPlaneControl.h"
#include "ImportBar.h"
#include "MeshInspectorController.h"
#include "MeshInspectorPanel.h"
#include "MeshRenderer.h"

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

        renderer_ = std::make_unique<MeshRenderer>(this);
        QWidget* view = renderer_->Widget();
        auto* overlay = new QVBoxLayout(view);
        overlay->setContentsMargins(20, 20, 20, 20);
        overlay->addWidget(CreateViewBar(), 0, Qt::AlignTop | Qt::AlignHCenter);

        panel_ = new MeshInspectorPanel;

        importBar_ = new ImportBar;
        controller_ = new MeshInspectorController(this);

        auto* body = new QHBoxLayout;
        body->setSpacing(0);
        body->addWidget(view, 1);
        body->addWidget(panel_);

        auto* central = new QWidget;
        auto* layout = new QVBoxLayout(central);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);
        layout->addWidget(CreateHeader());
        layout->addWidget(importBar_);
        layout->addLayout(body, 1);
        setCentralWidget(central);

        connect(panel_, &MeshInspectorPanel::ShowEdgesToggled, this,
                [this](bool on) { renderer_->SetEdgesVisible(on); });
        connect(panel_, &MeshInspectorPanel::FillCutSurfaceToggled, this,
                [this](bool on) { renderer_->SetCutFilled(on); });
        connect(panel_, &MeshInspectorPanel::ClipPlaneChanged, this, [this](int axis) {
            const auto* plane = panel_->ClipPlane(axis);
            renderer_->SetClipPlane(axis, plane->IsEnabledPlane(), plane->Position(), plane->IsFlipped());
        });
        ConnectImport();
        view->setFocus();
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
        const std::pair<QString, ViewDirection> views[] = {{tr("Isometric"), ViewDirection::Isometric},
                                                           {tr("Front"), ViewDirection::Front},
                                                           {tr("Right"), ViewDirection::Right},
                                                           {tr("Top"), ViewDirection::Top}};
        for (const auto& [name, direction] : views) {
            auto* button = new QPushButton(name);
            button->setCheckable(true);
            button->setFocusPolicy(Qt::TabFocus);
            group->addButton(button);
            // Clicking the checked button again undoes any rotation or zoom.
            connect(button, &QPushButton::clicked, this,
                    [this, direction = direction] { renderer_->SetViewDirection(direction); });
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
            const OpenedMesh& opened = *controller_->Opened();
            renderer_->ShowMesh(opened.surface, opened.enclosedVolume, opened.slicer.get());
            panel_->ShowFacts(controller_->Opened()->facts); // Also moves the clip planes to the new mesh.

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
}
