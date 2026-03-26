// main.cpp — application entry point.

#include <QApplication>

#include "MainWindow.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("Focus Timer");
    app.setOrganizationName("focustimer");
    // Keep running when the main window is closed so the tray icon remains usable.
    app.setQuitOnLastWindowClosed(false);

    MainWindow w;
    w.show();

    return app.exec();
}
