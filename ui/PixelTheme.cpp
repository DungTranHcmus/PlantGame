#include "PixelTheme.h"
#include <QDir>
#include <QFile>
#include <QFontDatabase>
#include <QFontMetrics>
#include <QImage>
#include <QPainter>

namespace ui::theme {
namespace {

QString g_family;   // ten font pixel da nap (rong neu khong co)

// To hinh chu nhat bo 4 goc n pixel (tao goc "bac thang" kieu pixel-art)
void fillNotched(QPainter& p, const QRect& r, const QColor& c, int n) {
    p.fillRect(QRect(r.left() + n, r.top(), r.width() - 2 * n, r.height()), c);
    p.fillRect(QRect(r.left(), r.top() + n, r.width(), r.height() - 2 * n), c);
}

} // namespace

void loadFonts() {
    const QDir dir(QStringLiteral(":/assets/fonts"));
    const QStringList files = dir.entryList({QStringLiteral("*.ttf"), QStringLiteral("*.otf")}, QDir::Files);
    for (const QString& f : files) {
        const int id = QFontDatabase::addApplicationFont(dir.filePath(f));
        if (id < 0) continue;
        const QStringList fams = QFontDatabase::applicationFontFamilies(id);
        if (!fams.isEmpty()) { g_family = fams.first(); break; }
    }
}

QFont font(int pixelSize, bool bold) {
    QFont f;
    if (!g_family.isEmpty()) {
        f.setFamily(g_family);
    } else {
        f.setFamilies({QStringLiteral("Press Start 2P"), QStringLiteral("Pixelify Sans"),
                       QStringLiteral("Silkscreen"), QStringLiteral("Consolas"),
                       QStringLiteral("Courier New"), QStringLiteral("monospace")});
    }
    f.setPixelSize(pixelSize);
    f.setBold(bold);
    f.setStyleStrategy(QFont::NoAntialias);   // chu "vo" rang cua, dung chat pixel
    f.setHintingPreference(QFont::PreferFullHinting);
    return f;
}

QRect drawPanel(QPainter& p, const QRect& r, const QColor& fill) {
    p.save();
    p.setPen(Qt::NoPen);
    p.setRenderHint(QPainter::Antialiasing, false);

    fillNotched(p, r, kOutline, 3);                               // vien ngoai
    const QRect in = r.adjusted(3, 3, -3, -3);
    fillNotched(p, in, fill, 1);                                  // nen
    p.fillRect(QRect(in.left() + 1, in.bottom() - kBottomShade + 1,
                     in.width() - 2, kBottomShade), fill.darker(112));      // mep toi duoi
    p.fillRect(QRect(in.left() + 1, in.top(), in.width() - 2, 2), fill.lighter(122)); // vach sang tren
    p.restore();
    return in.adjusted(0, 0, 0, -kBottomShade);
}

QRect drawHeaderPanel(QPainter& p, const QRect& r, const QString& title,
                      const QColor& headerColor, const QString& iconName,
                      int headerHeight, const QColor& bodyFill) {
    drawPanel(p, r, bodyFill);
    const QRect in = r.adjusted(3, 3, -3, -3);

    p.save();
    p.setPen(Qt::NoPen);
    p.setRenderHint(QPainter::Antialiasing, false);
    // Thanh tieu de (giu goc cat o phia tren)
    p.fillRect(QRect(in.left() + 1, in.top(), in.width() - 2, 1), headerColor);
    p.fillRect(QRect(in.left(), in.top() + 1, in.width(), headerHeight - 1), headerColor);
    p.fillRect(QRect(in.left(), in.top() + headerHeight - 2, in.width(), 2), headerColor.darker(130));

    int textX = in.left() + 10;
    if (!iconName.isEmpty()) {
        QPixmap ic;
        if (iconName.startsWith(QLatin1String(":/"))) {      // đường dẫn ảnh trong resource (vd. quest_header.png)
            ic = QPixmap(iconName);
            if (!ic.isNull()) ic = ic.scaled(24, 24, Qt::KeepAspectRatio, Qt::FastTransformation);
        } else {
            ic = icon(iconName, 2);
        }
        if (ic.isNull()) ic = icon(QStringLiteral("leaf"), 2);   // thiếu ảnh: dùng icon vẽ bằng code
        p.drawPixmap(in.left() + 8, in.top() + (headerHeight - ic.height()) / 2, ic);
        textX += ic.width() + 6;
    }
    p.setFont(font(15, true));
    p.setPen(kTextLight);
    p.drawText(QRect(textX, in.top(), in.right() - textX, headerHeight - 2),
               Qt::AlignVCenter | Qt::AlignLeft, title);
    p.restore();

    return QRect(in.left(), in.top() + headerHeight, in.width(),
                 in.height() - headerHeight - kBottomShade);
}

void drawSegmentBar(QPainter& p, const QRect& r, double fraction, const QColor& fill, int segments) {
    fraction = qBound(0.0, fraction, 1.0);
    p.save();
    p.setPen(Qt::NoPen);
    p.setRenderHint(QPainter::Antialiasing, false);

    p.fillRect(r, kOutline.lighter(125));
    const QRect in = r.adjusted(2, 2, -2, -2);
    p.fillRect(in, kTrough);

    const int w = qRound(in.width() * fraction);
    if (w > 0) {
        p.fillRect(QRect(in.left(), in.top(), w, in.height()), fill);
        p.fillRect(QRect(in.left(), in.top(), w, 3), fill.lighter(135));       // vach sang tren
        p.fillRect(QRect(in.left(), in.bottom() - 1, w, 2), fill.darker(120)); // vach toi duoi
    }
    for (int i = 1; i < segments; ++i) {                                       // vach chia o
        const int x = in.left() + in.width() * i / segments;
        p.fillRect(QRect(x - 1, in.top(), 2, in.height()),
                   x < in.left() + w ? QColor(255, 255, 255, 110) : QColor(0x9D, 0xD9, 0xC0));
    }
    p.restore();
}

QPixmap witheredCopy(const QPixmap& src) {
    QImage img = src.toImage().convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < img.height(); ++y) {
        QRgb* line = reinterpret_cast<QRgb*>(img.scanLine(y));
        for (int x = 0; x < img.width(); ++x) {
            const int a = qAlpha(line[x]);
            if (a == 0) continue;
            const int g = qGray(line[x]);
            // xam pha nau: giu do sang, doi sang tong nau kho
            line[x] = qRgba(qMin(255, g + 28), qMin(255, g + 12), qMax(0, g - 18), a);
        }
    }
    return QPixmap::fromImage(img);
}

void drawChip(QPainter& p, const QPoint& bottomCenter, const QString& text, const QRect& bounds,
              const QColor& fill, const QColor& textColor) {
    p.save();
    p.setFont(font(13, true));
    const int w = QFontMetrics(p.font()).horizontalAdvance(text) + 30;
    constexpr int h = 32;
    QRect r(bottomCenter.x() - w / 2, bottomCenter.y() - h, w, h);
    // giu chip nam trong vung cho phep
    r.moveLeft(qBound(bounds.left() + 4, r.left(), qMax(bounds.left() + 4, bounds.right() - w - 4)));
    if (r.top() < bounds.top() + 4) r.moveTop(bounds.top() + 4);
    const QRect in = drawPanel(p, r, fill);
    p.setPen(textColor);
    p.drawText(in, Qt::AlignCenter, text);
    p.restore();
}

} // namespace ui::theme
