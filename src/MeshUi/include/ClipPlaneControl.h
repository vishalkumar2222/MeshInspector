#pragma once
#include <QFrame>

class QCheckBox;
class QLabel;
class QSlider;
class QToolButton;

namespace meshui {
    // On/off, position and flip controls for one clipping plane.
    class ClipPlaneControl : public QFrame {
        Q_OBJECT
    public:
        explicit ClipPlaneControl(const QString& axis, QWidget* parent = nullptr);

        // Sets the positions the slider covers and moves it to the middle.
        void SetRange(double min, double max);
        void Reset(bool enabled);

        [[nodiscard]] bool IsEnabledPlane() const;
        [[nodiscard]] double Position() const;
        [[nodiscard]] bool IsFlipped() const;

    signals:
        void Changed();

    private:
        void Refresh();
        [[nodiscard]] int Decimals() const;

        double min_ = -0.5;
        double max_ = 0.5;
        QCheckBox* enabled_ = nullptr;
        QLabel* value_ = nullptr;
        QToolButton* flip_ = nullptr;
        QSlider* slider_ = nullptr;
    };
}
