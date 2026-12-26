#include "MeshInspectorPanel.h"

#include <QCheckBox>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "ClipPlaneControl.h"

namespace meshui {

    namespace {
        QLabel* MakeLabel(const QString& text, const char* objectName) {
            auto* label = new QLabel(text);
            label->setObjectName(objectName);
            return label;
        }

        QCheckBox* MakeOption(const QString& text) {
            auto* option = new QCheckBox(text);
            option->setChecked(true);
            return option;
        }
    }

    MeshInspectorPanel::MeshInspectorPanel(QWidget* parent) : QScrollArea(parent) {
        setObjectName("inspector");
        setFixedWidth(340);
        setWidgetResizable(true);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

        auto* content = new QWidget;
        content->setObjectName("inspectorContent");
        auto* layout = new QVBoxLayout(content);
        layout->setContentsMargins(24, 24, 24, 24);
        layout->setSpacing(28);

        AddClippingSection(layout);
        AddDisplaySection(layout);
        AddMeshSection(layout);
        layout->addStretch();

        setWidget(content);
    }

    void MeshInspectorPanel::AddClippingSection(QVBoxLayout* layout) {
        auto* reset = new QPushButton(tr("Reset"));
        reset->setObjectName("resetButton");
        reset->setFocusPolicy(Qt::TabFocus);
        connect(reset, &QPushButton::clicked, this, &MeshInspectorPanel::ResetPlanes);

        auto* title = new QHBoxLayout;
        title->addWidget(MakeLabel(tr("Clipping"), "panelTitle"), 1);
        title->addWidget(reset);

        auto* section = new QVBoxLayout;
        section->setSpacing(12);
        section->addLayout(title);

        const std::array<QString, 3> axes = {"X", "Y", "Z"};
        for (int axis = 0; axis < 3; ++axis) {
            planes_[axis] = new ClipPlaneControl(axes[axis]);
            connect(planes_[axis], &ClipPlaneControl::Changed, this,
                    [this, axis] { emit ClipPlaneChanged(axis); });
            section->addWidget(planes_[axis]);
        }
        layout->addLayout(section);
    }

    void MeshInspectorPanel::AddDisplaySection(QVBoxLayout* layout) {
        auto* fill = MakeOption(tr("Fill cut surface"));
        auto* edges = MakeOption(tr("Show mesh edges"));
        connect(fill, &QCheckBox::toggled, this, &MeshInspectorPanel::FillCutSurfaceToggled);
        connect(edges, &QCheckBox::toggled, this, &MeshInspectorPanel::ShowEdgesToggled);

        auto* section = new QVBoxLayout;
        section->setSpacing(4);
        section->addWidget(MakeLabel(tr("Display"), "sectionTitle"));
        section->addWidget(fill);
        section->addWidget(edges);
        layout->addLayout(section);
    }

    // The values stay as dashes until mesh loading is implemented.
    void MeshInspectorPanel::AddMeshSection(QVBoxLayout* layout) {
        auto* section = new QGridLayout;
        section->setVerticalSpacing(8);
        section->addWidget(MakeLabel(tr("Mesh"), "sectionTitle"), 0, 0, 1, 2);

        const QStringList names = {tr("Vertices"), tr("Cells"), tr("Edges"),
                                   tr("Size"), tr("Boundary edges"), tr("Max aspect ratio")};
        for (int i = 0; i < names.size(); ++i) {
            section->addWidget(MakeLabel(names[i], "statName"), i + 1, 0);
            section->addWidget(MakeLabel(QStringLiteral("\u2013"), "statValue"), i + 1, 1, Qt::AlignRight);
        }
        layout->addLayout(section);
    }

    void MeshInspectorPanel::ResetPlanes() {
        for (auto* plane : planes_) {
            plane->Reset(false);
        }
    }
}
