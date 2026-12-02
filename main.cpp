#include <QApplication>
#include "MainWindow.h"
#include "ui/PixelTheme.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName("PlantGame");
    ui::theme::loadFonts();   // nap font pixel trong assets/fonts (neu co), khong co thi dung font he thong
    MainWindow w;
    w.show();
    return app.exec();
}
