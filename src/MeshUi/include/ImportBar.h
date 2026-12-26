#pragma once
#include <QFrame>
#include <QTimer>

class QLabel;
class QProgressBar;
class QPushButton;

namespace meshui {
    // Slim bar with the file name, progress and a Cancel button. It appears only
    // when an import takes long enough to notice, so small files do not flash it.
    class ImportBar : public QFrame {
        Q_OBJECT
    public:
        explicit ImportBar(QWidget* parent = nullptr);

        void Start(const QString& fileName);
        void SetPercent(int percent);
        void ShowAnalysing(); // Shows a moving bar, as this stage has no percentage.
        void Finish();

    signals:
        void CancelClicked();

    private:
        QTimer showDelay_;
        QString shortName_;
        QLabel* text_ = nullptr;
        QLabel* percent_ = nullptr;
        QProgressBar* progress_ = nullptr;
        QPushButton* cancel_ = nullptr;
    };
}
