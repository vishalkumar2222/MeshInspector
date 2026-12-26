#include "MeshInspectorPanel.h"

#include <QCheckBox>
#include <QGridLayout>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QVBoxLayout>

#include "ClipPlaneControl.h"
#include "MeshFacts.h"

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

    // The values stay as dashes until a mesh is open.
    void MeshInspectorPanel::AddMeshSection(QVBoxLayout* layout) {
        auto* section = new QGridLayout;
        section->setVerticalSpacing(8);
        section->addWidget(MakeLabel(tr("Mesh"), "sectionTitle"), 0, 0, 1, 2);

        // Same order as in ShowFacts.
        const std::array<QString, 6> names = {tr("Vertices"), tr("Cells"), tr("Edges"),
                                              tr("Size"), tr("Boundary edges"), tr("Max aspect ratio")};
        for (int i = 0; i < static_cast<int>(names.size()); ++i) {
            section->addWidget(MakeLabel(names[i], "statName"), i + 1, 0);
            values_[i] = MakeLabel(QStringLiteral("\u2013"), "statValue");
            section->addWidget(values_[i], i + 1, 1, Qt::AlignRight);
        }
        layout->addLayout(section);
    }

    void MeshInspectorPanel::ShowFacts(const meshanalysis::MeshFacts& facts) {
        const QLocale locale;
        const auto count = [&locale](size_t value) { return locale.toString(static_cast<qulonglong>(value)); };
        const auto number = [&locale](double value) { return locale.toString(value, 'g', 5); };

        const QString none = QStringLiteral("\u2013");
        const bool solid = facts.hasSolidCells;

        const auto& stats = facts.statistics;
        const auto size = stats.Extents();
        const std::array<QString, 6> texts = {
            count(stats.vertexCount),
            count(stats.cellCount),
            solid ? none : count(stats.totalEdgeCount),
            QStringLiteral("%1 \u00d7 %2 \u00d7 %3").arg(number(size.x), number(size.y), number(size.z)),
            solid ? none : count(facts.boundaryEdgeCount),
            solid ? none : number(facts.maxAspectRatio)};
        for (size_t i = 0; i < texts.size(); ++i) {
            values_[i]->setText(texts[i]);
        }

        const auto& bounds = stats.bounds;
        planes_[0]->SetRange(bounds.min.x, bounds.max.x);
        planes_[1]->SetRange(bounds.min.y, bounds.max.y);
        planes_[2]->SetRange(bounds.min.z, bounds.max.z);
    }

    void MeshInspectorPanel::ResetPlanes() {
        for (auto* plane : planes_) {
            plane->Reset(false);
        }
    }
}
