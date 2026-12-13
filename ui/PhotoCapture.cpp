#include "ui/PhotoCapture.h"
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QGraphicsOpacityEffect>
#include <QPainter>
#include <QPropertyAnimation>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QWidget>

namespace ui::photo {

QPixmap grabScene(QWidget* view) {
    const qreal dpr = view->devicePixelRatioF();
    QPixmap pm((view->size() * dpr).expandedTo(QSize(1, 1)));
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);
    // Chỉ DrawWindowBackground (không DrawChildren): gọi paintEvent của GameView nhưng bỏ hết HUD đặt trên nó
    view->render(&pm, QPoint(), QRegion(), QWidget::DrawWindowBackground);
    return pm;
}

void flash(QWidget* over) {
    auto* f = new QWidget(over);
    f->setAttribute(Qt::WA_TransparentForMouseEvents);
    f->setAutoFillBackground(true);
    QPalette pal = f->palette();
    pal.setColor(QPalette::Window, Qt::white);
    f->setPalette(pal);
    f->setGeometry(over->rect());
    auto* fx = new QGraphicsOpacityEffect(f);
    f->setGraphicsEffect(fx);
    f->show();
    f->raise();

    auto* anim = new QPropertyAnimation(fx, "opacity", f);
    anim->setDuration(260);
    anim->setStartValue(0.85);
    anim->setEndValue(0.0);
    anim->setEasingCurve(QEasingCurve::OutQuad);
    QObject::connect(anim, &QPropertyAnimation::finished, f, &QWidget::deleteLater);
    anim->start();
}

QString suggestedFileName(const QString& plantName) {
    QString name = plantName;
    name.replace(QRegularExpression(QStringLiteral("[^A-Za-z0-9_-]+")), QStringLiteral("_"));   // tên file an toàn trên mọi hệ điều hành
    while (name.startsWith(QLatin1Char('_'))) name.remove(0, 1);          // bỏ "_" thừa ở đầu/cuối (vd "Tomato!" -> "Tomato")
    while (name.endsWith(QLatin1Char('_'))) name.chop(1);
    if (name.isEmpty()) name = QStringLiteral("Plant");
    return QStringLiteral("%1_%2.png").arg(name, QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss")));
}

SaveResult askAndSave(QWidget* parent, const QPixmap& photo, const QString& plantName, QString* savedPath) {
    QString dir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    if (dir.isEmpty()) dir = QDir::homePath();

    const QString pngFilter = QStringLiteral("PNG image (*.png)");
    const QString jpgFilter = QStringLiteral("JPEG image (*.jpg *.jpeg)");
    QString selected = pngFilter;
    QString path = QFileDialog::getSaveFileName(parent, QStringLiteral("Save photo"),
                                                QDir(dir).filePath(suggestedFileName(plantName)),
                                                pngFilter + QStringLiteral(";;") + jpgFilter, &selected);
    if (path.isEmpty()) return SaveResult::Cancelled;

    // Người dùng quên đuôi file => thêm theo bộ lọc đang chọn
    const QString suffix = QFileInfo(path).suffix().toLower();
    if (suffix != QLatin1String("png") && suffix != QLatin1String("jpg") && suffix != QLatin1String("jpeg"))
        path += (selected == jpgFilter) ? QStringLiteral(".jpg") : QStringLiteral(".png");

    const bool jpg = path.endsWith(QLatin1String(".jpg"), Qt::CaseInsensitive) || path.endsWith(QLatin1String(".jpeg"), Qt::CaseInsensitive);
    QPixmap out = photo;
    if (jpg) {                                      // JPG không có độ trong suốt: đặt lên nền trắng
        QPixmap flat(photo.size());
        flat.setDevicePixelRatio(photo.devicePixelRatio());
        flat.fill(Qt::white);
        QPainter p(&flat);
        p.drawPixmap(0, 0, photo);
        p.end();
        out = flat;
    }
    if (!out.save(path, jpg ? "JPG" : "PNG", jpg ? 95 : -1)) return SaveResult::Failed;
    if (savedPath) *savedPath = path;
    return SaveResult::Saved;
}

} // namespace ui::photo
