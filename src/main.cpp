#include "MainWindow.h"

#include <QApplication>
#include <QFont>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("DartStream");
    QApplication::setApplicationVersion(DARTSTREAM_VERSION);
    QApplication::setOrganizationName("DartStream");

    QFont appFont = app.font();
    appFont.setPointSize(9);
    app.setFont(appFont);

    MainWindow window;
    window.show();

    return app.exec();
}
