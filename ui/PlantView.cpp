#include "PlantView.h"
#include "PixelTheme.h"
#include "core/Plant.h"
#include <QMouseEvent>
#include <QPainter>
#include <cmath>

namespace ui {
using namespace theme;

namespace {
constexpr int kSprite   = 32;   // sprite goc 32x32
constexpr int kLogicalH = 42;   // sprite + chau (don vi pixel goc)
}

PlantView::PlantView(QWidget* parent) : QWidget(parent) {
    setMinimumSize(minimumSizeHint());
    setCursor(Qt::PointingHandCursor);
}

void PlantView::setPlant(const pg::Plant* plant) {
    m_plant = plant;
    update();
}

PlantView::Layout PlantView::layoutNow() const {
    const int s = qBound(3, qMin(width() / (kSprite + 4), height() / (kLogicalH + 2)), 14);
    const int w = kSprite * s;
    return {QRect((width() - w) / 2, (height() - kLogicalH * s) / 2, w, w), s};
}

QPixmap PlantView::spriteFor(const pg::Plant& p) {
    const QString path = QString::fromStdString(pg::framePath(p.species(), p.frameIndex()));
    const QString key = p.isWithered() ? path + QStringLiteral("#w") : path;
    auto it = m_cache.constFind(key);
    if (it != m_cache.constEnd()) return *it;
    QPixmap pm(path);
    if (p.isWithered() && !pm.isNull()) pm = witheredCopy(pm);
    m_cache.insert(key, pm);
    return pm;
}

void PlantView::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, false);
    p.setRenderHint(QPainter::SmoothPixmapTransform, false);   // giu net pixel

    const Layout L = layoutNow();
    const int s = L.scale;
    const int x0 = L.sprite.left(), y0 = L.sprite.top();
    auto px = [&](int lx, int ly, int lw, int lh, const QColor& c) {
        p.fillRect(QRect(x0 + lx * s, y0 + ly * s, lw * s, lh * s), c);
    };

    // bong duoi chau
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 34));
    p.drawEllipse(QRect(x0 + 5 * s, y0 + 39 * s, 22 * s, 4 * s));

    // chau dat nung (ve bang o vuong -> pixel-art)
    px(8, 30, 16, 3, QColor(0xD9, 0x8A, 0x55));      // mieng chau
    px(8, 30, 16, 1, QColor(0xEE, 0xA8, 0x72));
    px(9, 33, 14, 6, QColor(0xC1, 0x6C, 0x3F));      // than chau
    px(9, 33, 3, 6, QColor(0xD9, 0x8A, 0x55));       // sang ben trai
    px(20, 33, 3, 6, QColor(0xA3, 0x56, 0x30));      // toi ben phai
    px(10, 39, 12, 1, QColor(0x8C, 0x47, 0x28));     // day chau

    if (!m_plant) {
        p.setPen(kText);
        p.setFont(theme::font(16, true));
        p.drawText(QRect(0, y0 + 8 * s, width(), 4 * s), Qt::AlignHCenter | Qt::AlignTop,
                   QStringLiteral("Empty pot"));
        return;
    }

    const QPixmap pm = spriteFor(*m_plant);
    if (!pm.isNull()) p.drawPixmap(L.sprite, pm);

    // sau: ve de len cay, toa do chuan hoa 0..1 tren anh cay
    const QPixmap bug = theme::icon(QStringLiteral("bug"), pestIconScale(s));
    for (const pg::Pest& pest : m_plant->pests()) {
        p.drawPixmap(x0 + int(pest.x * L.sprite.width()) - bug.width() / 2,
                     y0 + int(pest.y * L.sprite.height()) - bug.height() / 2, bug);
    }
}

void PlantView::mousePressEvent(QMouseEvent* e) {
    if (e->button() != Qt::LeftButton) return;
    if (m_plant) {
        const Layout L = layoutNow();
        const int half = theme::icon(QStringLiteral("bug"), pestIconScale(L.scale)).width() / 2 + 6;
        const auto& pests = m_plant->pests();
        for (int i = int(pests.size()) - 1; i >= 0; --i) {            // con tren cung truoc
            const QPoint c(L.sprite.left() + int(pests[i].x * L.sprite.width()),
                           L.sprite.top()  + int(pests[i].y * L.sprite.height()));
            if (std::abs(e->position().x() - c.x()) <= half && std::abs(e->position().y() - c.y()) <= half) {
                emit pestClicked(i);
                return;
            }
        }
    }
    emit plantClicked();
}

} // namespace ui
