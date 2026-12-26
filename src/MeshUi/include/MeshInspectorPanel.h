#pragma once
#include <QScrollArea>
#include <array>

class QCheckBox;
class QLabel;
class QVBoxLayout;

namespace meshanalysis {
    struct MeshFacts;
}

namespace meshui {
    class ClipPlaneControl;

    // Right-hand panel: clipping planes, display options and mesh facts.
    class MeshInspectorPanel : public QScrollArea {
        Q_OBJECT
    public:
        explicit MeshInspectorPanel(QWidget* parent = nullptr);

        // axis: 0 = X, 1 = Y, 2 = Z.
        [[nodiscard]] ClipPlaneControl* ClipPlane(int axis) const { return planes_[axis]; }

        // Fills in the Mesh section and fits the clip sliders to the mesh.
        void ShowFacts(const meshanalysis::MeshFacts& facts);

    signals:
        void ClipPlaneChanged(int axis);
        void FillCutSurfaceToggled(bool on);
        void ShowEdgesToggled(bool on);

    private:
        void AddClippingSection(QVBoxLayout* layout);
        void AddDisplaySection(QVBoxLayout* layout);
        void AddMeshSection(QVBoxLayout* layout);
        void ResetPlanes();

        std::array<ClipPlaneControl*, 3> planes_{};
        std::array<QLabel*, 6> values_{};
    };
}
