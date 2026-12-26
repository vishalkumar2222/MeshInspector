#include "ClipPlaneControl.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QSignalBlocker>
#include <QSlider>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

namespace meshui {

    namespace {
        constexpr int SliderSteps = 1000;
    }

    ClipPlaneControl::ClipPlaneControl(const QString& axis, QWidget* parent) : QFrame(parent) {
        setObjectName("clipPlane");

        enabled_ = new QCheckBox(tr("%1 plane").arg(axis));
        value_ = new QLabel;
        value_->setObjectName("planeValue");

        flip_ = new QToolButton;
        flip_->setCheckable(true);
        flip_->setFocusPolicy(Qt::TabFocus);
        flip_->setIcon(QIcon(":/icons/flip.svg"));
        flip_->setIconSize({18, 18});
        flip_->setFixedSize(40, 40);
        flip_->setToolTip(tr("Flip side"));
        flip_->setAccessibleName(tr("Flip %1 plane").arg(axis));

        slider_ = new QSlider(Qt::Horizontal);
        slider_->setRange(0, SliderSteps);
        slider_->setPageStep(SliderSteps / 20);
        slider_->setAccessibleName(tr("%1 plane position").arg(axis));

        auto* top = new QHBoxLayout;
        top->setSpacing(10);
        top->addWidget(enabled_, 1);
        top->addWidget(value_);
        top->addWidget(flip_);

        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(14, 8, 8, 10);
        layout->setSpacing(2);
        layout->addLayout(top);
        layout->addWidget(slider_);

        Reset(false);

        const auto onEdit = [this] {
            Refresh();
            emit Changed();
        };
        connect(enabled_, &QCheckBox::toggled, this, onEdit);
        connect(flip_, &QToolButton::toggled, this, onEdit);
        connect(slider_, &QSlider::valueChanged, this, onEdit);
    }

    void ClipPlaneControl::SetRange(double min, double max) {
        min_ = min;
        max_ = max;
        Reset(IsEnabledPlane());
    }

    void ClipPlaneControl::Reset(bool enabled) {
        {
            // Report one change, not one per control.
            const QSignalBlocker blockers[] = {
                QSignalBlocker(enabled_), QSignalBlocker(flip_), QSignalBlocker(slider_)};
            enabled_->setChecked(enabled);
            flip_->setChecked(false);
            slider_->setValue(SliderSteps / 2);
        }
        Refresh();
        emit Changed();
    }

    bool ClipPlaneControl::IsEnabledPlane() const { return enabled_->isChecked(); }

    double ClipPlaneControl::Position() const {
        return min_ + (max_ - min_) * slider_->value() / SliderSteps;
    }

    bool ClipPlaneControl::IsFlipped() const { return flip_->isChecked(); }

    // Enough decimals to see one slider step, whatever the mesh size.
    int ClipPlaneControl::Decimals() const {
        const double range = max_ - min_;
        return range > 0.0 ? std::clamp(3 - static_cast<int>(std::floor(std::log10(range))), 0, 9) : 3;
    }

    void ClipPlaneControl::Refresh() {
        const bool on = IsEnabledPlane();
        value_->setText(on ? QString::number(Position(), 'f', Decimals()) : tr("Off"));
        flip_->setEnabled(on);
        slider_->setEnabled(on);
        slider_->update();

        // Re-apply the stylesheet so the [active] background takes effect.
        setProperty("active", on);
        style()->unpolish(this);
        style()->polish(this);
    }
}
