#include "MeshInspectorController.h"

#include <QElapsedTimer>
#include <QFileInfo>
#include <QThread>
#include <new>
#include <utility>

#include "MeshImport.h"
#include "VtkMeshAdapter.h"

namespace meshui {

    namespace {
        constexpr qint64 ProgressIntervalMs = 50; // At most 20 updates a second.
    }

    MeshInspectorController::MeshInspectorController(QObject* parent) : QObject(parent) {}

    MeshInspectorController::~MeshInspectorController() {
        if (worker_) {
            cancel_ = true;
            worker_->wait();
        }
    }

    void MeshInspectorController::OpenMesh(const QString& path) {
        if (IsImporting()) {
            return;
        }
        const QFileInfo file(path);
        const QString fileName = file.fileName();
        const auto filePath = file.filesystemFilePath();

        cancel_ = false;
        worker_.reset(QThread::create([this, filePath, fileName] {
            QElapsedTimer sinceReport;
            const auto onProgress = [this, &sinceReport](double fraction) {
                if (!sinceReport.isValid() || sinceReport.elapsed() >= ProgressIntervalMs) {
                    sinceReport.start();
                    emit ImportProgress(static_cast<int>(fraction * 100.0));
                }
                return !cancel_;
            };
            QString error;
            std::shared_ptr<OpenedMesh> opened;
            try {
                auto result = meshio::ImportMesh(filePath, onProgress);
                error = QString::fromStdString(result.error);
                if (result.status == meshio::ImportStatus::Ok) {
                    emit AnalysisStarted();
                    opened = std::make_shared<OpenedMesh>();
                    opened->mesh = std::move(result.mesh);
                    for (const auto& warning : result.warnings) {
                        opened->warnings << QString::fromStdString(warning);
                    }
                    opened->facts = meshanalysis::ComputeMeshFacts(opened->mesh);
                    if (!cancel_) {
                        opened->surface = meshrendering::ToPolyData(opened->mesh);
                        opened->enclosedVolume = meshrendering::EnclosedVolume(opened->surface);
                        if (opened->enclosedVolume != 0.0) {
                            opened->slicer = std::make_unique<meshrendering::MeshSlicer>(opened->mesh);
                        }
                    }
                }
            } catch (const std::bad_alloc&) {
                opened.reset();
                error = tr("There is not enough memory to load this file.");
            }

            // Hand the result to the UI thread.
            QMetaObject::invokeMethod(
                this, [this, fileName, error, opened] { FinishImport(fileName, error, opened); },
                Qt::QueuedConnection);
        }));

        emit ImportStarted(fileName);
        worker_->start();
    }

    void MeshInspectorController::CancelImport() { cancel_ = true; }

    void MeshInspectorController::FinishImport(const QString& fileName, const QString& error,
                                               std::shared_ptr<OpenedMesh> opened) {
        worker_->wait();
        worker_.reset();

        // Cancel can arrive just after the last check in the worker.
        if (cancel_) {
            emit ImportCancelled();
        } else if (!opened) {
            emit ImportFailed(fileName, error);
        } else {
            opened_ = std::move(opened);
            emit MeshLoaded(fileName);
        }
    }
}
