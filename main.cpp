#include "mainwindow.h"
#include "solarsystem.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MainWindow w;

    SolarSystem solarSystem;
    solarSystem.initialize(true);

    w.show();
    return a.exec();
}
