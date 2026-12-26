#include <QApplication>
#include <QSurfaceFormat>
#include <QVTKOpenGLNativeWidget.h>

#include "MainWindow.h"

int main(int argc, char* argv[]) {
    // VTK needs its OpenGL format set before the QApplication exists.
    QSurfaceFormat::setDefaultFormat(QVTKOpenGLNativeWidget::defaultFormat());

    QApplication app(argc, argv);
    meshui::MainWindow window;
    window.show();
    return app.exec();
}
