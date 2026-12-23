#include <QApplication>
#include "Windows/Simulator/SimulatorWindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    SimulatorWnd window;
    window.setWindowState(Qt::WindowMaximized);
    window.show();
    return app.exec();
}
