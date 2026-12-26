#pragma once
#include <QMainWindow>
#include <memory>

class QLabel;
class QPushButton;

namespace meshui {
    class ImportBar;
    class MeshInspectorController;
    class MeshInspectorPanel;
    class MeshRenderer;

    class MainWindow : public QMainWindow {
        Q_OBJECT
    public:
        explicit MainWindow(QWidget* parent = nullptr);
        ~MainWindow() override;

    private:
        QWidget* CreateHeader();
        QWidget* CreateViewBar();
        void ConnectImport();
        void ChooseMesh();
        void ShowMessage(int icon, const QString& text, const QString& details);

        std::unique_ptr<MeshRenderer> renderer_;
        MeshInspectorPanel* panel_ = nullptr;
        QLabel* meshName_ = nullptr;
        QPushButton* open_ = nullptr;
        ImportBar* importBar_ = nullptr;
        MeshInspectorController* controller_ = nullptr;
    };
}
