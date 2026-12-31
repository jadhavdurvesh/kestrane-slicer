#include "app/MainWindow.h"

#include <QApplication>
#include <QFont>
#include <QSurfaceFormat>
#include <QVTKOpenGLNativeWidget.h>

int main(int argc, char *argv[])
{
    // VTK's Qt widget must use the surface format it expects before
    // QApplication creates the first OpenGL context.
    QSurfaceFormat::setDefaultFormat(QVTKOpenGLNativeWidget::defaultFormat());

    QApplication app(argc, argv);
    QApplication::setApplicationName("Kestrane Slicer");
    QApplication::setOrganizationName("Kestrane");
    QApplication::setApplicationVersion("0.4.0");

    QFont font("Segoe UI", 10);
    app.setFont(font);

    MainWindow window;
    window.show();

    return app.exec();
}
