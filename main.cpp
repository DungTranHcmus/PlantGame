#include <QApplication>
#include "MainWindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName("PlantGame");
    MainWindow w;
    w.show();
    return app.exec();
}