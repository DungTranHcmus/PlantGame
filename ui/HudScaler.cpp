#include "HudScaler.h"
#include <QColor>
#include <QGridLayout>
#include <QIcon>
#include <QImage>
#include <QLabel>
#include <QLayout>
#include <QPushButton>
#include <QVariant>
#include <cmath>
#include <utility>
#include "UiScale.h"

namespace ui {
namespace {

// Chuông thông báo vẽ bằng code (11x11, phóng nearest-neighbor) nên không cần thêm file ảnh.
QPixmap bellPixmap(int px) {
    static const char* kBell[11] = {
        "....ooo....", "...oyyyo...", "..oyyyyyo..", "..oyyyyyo..", "..oyyyyyo..", ".oyyyyyyyo.",
        ".oyyyyyyyo.", "oyyyyyyyyyo", "ooooooooooo", "....oyo....", ".....o....."};
    QImage img(11, 11, QImage::Format_ARGB32);
    img.fill(Qt::transparent);
    for (int y = 0; y < 11; ++y)
        for (int x = 0; x < 11; ++x) {
            const char c = kBell[y][x];
            if (c == 'o') img.setPixelColor(x, y, QColor("#7a4b00"));
            else if (c == 'y') img.setPixelColor(x, y, QColor("#ffd23f"));
        }
    return QPixmap::fromImage(img).scaled(px, px, Qt::KeepAspectRatio, Qt::FastTransformation);
}

} // namespace

QPixmap pixelPixmap(const QString& file, int px) {
    if (file == QLatin1String("builtin:bell")) return bellPixmap(px);
    const QPixmap pm(QStringLiteral(":/assets/ui/%1").arg(file));
    if (pm.isNull() || pm.width() == px) return pm;
    return pm.scaled(px, px, Qt::KeepAspectRatio, Qt::FastTransformation);
}

HudScaler::HudScaler(QWidget* styleTarget, QWidget* hudRoot, QString baseQss)
    : m_styleTarget(styleTarget), m_root(hudRoot), m_baseQss(std::move(baseQss)) {}

bool HudScaler::apply(int windowWidth, int windowHeight) {
    const double s = uiScaleFor(windowWidth, windowHeight);
    if (std::abs(s - m_scale) < 0.01) return false;
    m_scale = s;

    m_styleTarget->setStyleSheet(scaleQss(m_baseQss, s));

    auto base = [](QObject* o, const char* key, int current) {
        const QVariant v = o->property(key);
        if (v.isValid()) return v.toInt();
        o->setProperty(key, current);
        return current;
    };
    auto fixedLen = [](int mn, int mx) { return mn == mx && mx > 0 && mx < QWIDGETSIZE_MAX; };

    const auto widgets = m_root->findChildren<QWidget*>();
    for (QWidget* w : widgets) {
        const QSize mn = w->minimumSize(), mx = w->maximumSize();
        if (fixedLen(mn.width(), mx.width()))   w->setFixedWidth(scaled(base(w, "uiBaseW", mx.width()), s));
        if (fixedLen(mn.height(), mx.height())) w->setFixedHeight(scaled(base(w, "uiBaseH", mx.height()), s));

        const QString file = w->property("pxIconFile").toString();
        if (!file.isEmpty()) {                       // icon pixel-art: dựng lại đúng cỡ mới
            const int px = scaled(w->property("pxIconPx").toInt(), s);
            const QPixmap pm = pixelPixmap(file, px);
            if (auto* lbl = qobject_cast<QLabel*>(w)) {
                lbl->setPixmap(pm);
            } else if (auto* btn = qobject_cast<QPushButton*>(w)) {
                btn->setIcon(QIcon(pm));
                btn->setIconSize(QSize(px, px));
            }
        }
    }

    auto scaleLayout = [&](QLayout* l) {
        const QMargins m = l->contentsMargins();
        l->setContentsMargins(scaled(base(l, "uiML", m.left()), s),  scaled(base(l, "uiMT", m.top()), s),
                              scaled(base(l, "uiMR", m.right()), s), scaled(base(l, "uiMB", m.bottom()), s));
        if (auto* g = qobject_cast<QGridLayout*>(l)) {
            if (g->horizontalSpacing() >= 0) g->setHorizontalSpacing(scaled(base(g, "uiSH", g->horizontalSpacing()), s));
            if (g->verticalSpacing() >= 0)   g->setVerticalSpacing(scaled(base(g, "uiSV", g->verticalSpacing()), s));
        } else if (l->spacing() >= 0) {
            l->setSpacing(scaled(base(l, "uiSp", l->spacing()), s));
        }
    };
    if (m_root->layout()) scaleLayout(m_root->layout());
    for (QLayout* l : m_root->findChildren<QLayout*>()) scaleLayout(l);
    return true;
}

} // namespace ui
