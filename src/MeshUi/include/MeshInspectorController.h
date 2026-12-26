#pragma once
#include <QObject>
#include <QString>
#include <QStringList>
#include <atomic>
#include <memory>
#include <vtkPolyData.h>
#include <vtkSmartPointer.h>

#include "Mesh.h"
#include "MeshFacts.h"
#include "MeshSlicer.h"

class QThread;

namespace meshui {
    // A mesh with everything the window shows about it.
    struct OpenedMesh {
        meshcore::Mesh mesh;
        meshanalysis::MeshFacts facts;
        vtkSmartPointer<vtkPolyData> surface;
        double enclosedVolume = 0.0; // Zero if the surface is not closed.
        std::unique_ptr<meshrendering::MeshSlicer> slicer; // Uses mesh. Null if the surface is not closed.
        QStringList warnings; // What the import left out.
    };

    // Owns the open mesh and imports files on a background thread. Every signal
    // reaches the UI on the UI thread.
    class MeshInspectorController : public QObject {
        Q_OBJECT
    public:
        explicit MeshInspectorController(QObject* parent = nullptr);
        ~MeshInspectorController() override; // Cancels a running import.

        // Does nothing while another import is running.
        void OpenMesh(const QString& path);
        void CancelImport();

        [[nodiscard]] bool IsImporting() const { return worker_ != nullptr; }
        // Null until a mesh has loaded. A failed or cancelled import keeps the last one.
        [[nodiscard]] const OpenedMesh* Opened() const { return opened_.get(); }

    signals:
        void ImportStarted(const QString& fileName);
        void ImportProgress(int percent);
        void AnalysisStarted();
        // Exactly one of these follows ImportStarted.
        void MeshLoaded(const QString& fileName);
        void ImportCancelled();
        void ImportFailed(const QString& fileName, const QString& reason);

    private:
        // opened is null if the import failed or was cancelled.
        void FinishImport(const QString& fileName, const QString& error, std::shared_ptr<OpenedMesh> opened);

        std::shared_ptr<OpenedMesh> opened_;
        std::unique_ptr<QThread> worker_;
        std::atomic<bool> cancel_{false};
    };
}
