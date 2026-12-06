#include <QApplication>
#include "MainWindow.h"
#include "ui/PixelTheme.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName("PlantGame");
    ui::theme::loadFonts();   // nap font pixel trong assets/fonts (neu co), khong co thi dung font he thong
    MainWindow w;
    w.showMaximized();        // mở ở dạng phóng to tối đa: còn thanh tiêu đề (—, ▢, X), không che taskbar. F11 = toàn màn hình không viền
    return app.exec();
}
