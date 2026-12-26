#include "ImportBar.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>

namespace meshui {

    ImportBar::ImportBar(QWidget* parent) : QFrame(parent) {
        setObjectName("importBar");

        text_ = new QLabel;
        text_->setTextFormat(Qt::PlainText); // File names may contain markup characters.
        progress_ = new QProgressBar;
        progress_->setRange(0, 100);
        progress_->setTextVisible(false);
        progress_->setAccessibleName(tr("Import progress"));
        percent_ = new QLabel;
        percent_->setObjectName("importPercent");
        percent_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        percent_->setMinimumWidth(40); // Keeps the bar still as digits are added.
        cancel_ = new QPushButton(tr("Cancel"));
        cancel_->setObjectName("cancelButton");
        cancel_->setFocusPolicy(Qt::TabFocus);

        auto* layout = new QHBoxLayout(this);
        layout->setContentsMargins(20, 4, 10, 4);
        layout->setSpacing(16);
        layout->addWidget(text_);
        layout->addWidget(progress_, 1);
        layout->addWidget(percent_);
        layout->addWidget(cancel_);

        showDelay_.setSingleShot(true);
        showDelay_.setInterval(200);
        connect(&showDelay_, &QTimer::timeout, this, &QWidget::show);
        connect(cancel_, &QPushButton::clicked, this, [this] {
            cancel_->setEnabled(false);
            emit CancelClicked();
        });
        hide();
    }

    void ImportBar::Start(const QString& fileName) {
        shortName_ = fontMetrics().elidedText(fileName, Qt::ElideMiddle, 320);
        text_->setText(tr("Opening %1").arg(shortName_));
        cancel_->setEnabled(true);
        progress_->setRange(0, 100);
        SetPercent(0);
        showDelay_.start();
    }

    void ImportBar::SetPercent(int percent) {
        progress_->setValue(percent);
        percent_->setText(tr("%1%").arg(percent));
    }

    void ImportBar::ShowAnalysing() {
        text_->setText(tr("Analysing %1").arg(shortName_));
        progress_->setRange(0, 0);
        percent_->clear();
    }

    void ImportBar::Finish() {
        showDelay_.stop();
        hide();
    }
}
