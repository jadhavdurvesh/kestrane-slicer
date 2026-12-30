#include "app/MainWindow.h"

#include <QApplication>
#include <QFont>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("Kestrane Slicer");
    QApplication::setOrganizationName("Kestrane");
    QApplication::setApplicationVersion("0.1.0");

    QFont font("Segoe UI", 10);
    app.setFont(font);

    MainWindow window;
    window.show();

    return app.exec();
}
