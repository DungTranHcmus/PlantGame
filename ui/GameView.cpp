#include "GameView.h"
#include <QMouseEvent>
#include <QPainter>
#include <algorithm>
#include <cmath>
#include "PixelTheme.h"
#include "core/Plant.h"

GameView::GameView(QWidget* parent) : GameView(QStringLiteral(":/assets/ui/background.png"), parent) {}

GameView::GameView(const QString& backgroundPath, QWidget* parent) : QWidget(parent) {
    m_defaultPath = backgroundPath;
    m_bg.load(backgroundPath);
    setMinimumSize(480, 270);
}

void GameView::setBackground(const QString& resPath) {
    const bool usable = !resPath.isEmpty() && !QPixmap(resPath).isNull();
    m_customBg = usable;
    m_bg.load(usable ? resPath : m_defaultPath);
    update();
}

void GameView::setCleanBackground(const QString& resPath) {
    m_cleanBg.load(resPath);
    update();
}

void GameView::setPotSkin(const QString& resPath, double rimRow) {
    if (resPath == m_potPath && rimRow == m_rimRow) return;
    m_potPath = resPath;
    m_rimRow = rimRow;
    m_potPm = QPixmap(resPath);       // không đọc được ảnh => về chậu vẽ sẵn trong nền
    update();
}

// Chậu nào cũng rộng tối đa ~30% ảnh, cao tối đa ~68%, và không phóng quá cỡ 1 ô pixel của nền (ảnh 1376 rộng = 128 ô)
double GameView::potScaleImg() const {
    const QSize img = m_bg.imageSize();
    const double unit = img.width() / 128.0;
    const double byW = 0.305 * img.width()  / std::max(1, m_potPm.width());
    const double byH = 0.677 * img.height() / std::max(1, m_potPm.height());
    return std::min({unit, byW, byH});
}

QPointF GameView::baseImg() const {
    const QSize img = m_bg.imageSize();
    if (!skinVisible()) return QPointF(m_base.x() * img.width(), m_base.y() * img.height());
    const double s = potScaleImg();
    const double floorY = img.height() * (684.0 / 768.0);       // chậu đứng trên cùng một đường sàn
    const double top = floorY - m_potPm.height() * s;
    return QPointF(img.width() * 0.5, top + m_rimRow * s);
}

QRect GameView::potSkinRect(const ui::CoverMap& cm) const {
    const QSize img = m_bg.imageSize();
    const double s = potScaleImg();
    const double w = m_potPm.width() * s, h = m_potPm.height() * s;
    const QPointF bottom(img.width() * 0.5, img.height() * (684.0 / 768.0));
    return cm.toWidget(QRectF(bottom.x() - w / 2, bottom.y() - h, w, h)).toAlignedRect();
}

void GameView::enablePot(const QPointF& baseCenter, double spriteWidth) {
    m_potEnabled = true;
    m_base = baseCenter;
    m_spriteW = spriteWidth;
    setMouseTracking(true);
    update();
}

void GameView::setPlant(const pg::Plant* plant) {
    m_plant = plant;
    update();
}

QRect GameView::spriteRect(const ui::CoverMap& cm) const {
    const QSize img = m_bg.imageSize();
    const QPointF base = cm.toWidget(baseImg());
    const double side = m_spriteW * img.width() * cm.scale;   // sprite vuông
    return QRectF(base.x() - side / 2, base.y() - side, side, side).toAlignedRect();
}

QRect GameView::potArea(const ui::CoverMap& cm) const {
    // Cây + thân chậu (chậu rộng ~27% ảnh, sâu ~37% chiều cao ảnh tính từ miệng chậu)
    const QSize img = m_bg.imageSize();
    const QRect sr = spriteRect(cm);
    if (skinVisible()) return potSkinRect(cm).united(sr);
    const int halfW = int(0.133 * img.width() * cm.scale);
    const int bottom = sr.bottom() + int(0.375 * img.height() * cm.scale);
    return QRect(sr.center().x() - halfW, sr.top(), halfW * 2, bottom - sr.top());
}

QPixmap GameView::spriteFor(const pg::Plant& plant) {
    const QString path = QString::fromStdString(pg::framePath(plant.species(), plant.frameIndex()));
    const QString key = plant.isWithered() ? path + QStringLiteral("#w") : path;
    auto it = m_spriteCache.constFind(key);
    if (it != m_spriteCache.constEnd()) return *it;
    QPixmap pm(path);
    if (plant.isWithered() && !pm.isNull()) pm = ui::theme::witheredCopy(pm);   // cây héo: xám nâu
    m_spriteCache.insert(key, pm);
    return pm;
}

void GameView::paintEvent(QPaintEvent*) {
    QPainter p(this);
    if (m_potEnabled && useCleanBg()) m_cleanBg.paint(p, size());   // nền không chậu, skin vẽ lên
    else                              m_bg.paint(p, size());
    if (!m_potEnabled) return;

    const ui::CoverMap cm = m_bg.map(size());
    const QRect sr = spriteRect(cm);

    if (skinVisible()) {
        p.setRenderHint(QPainter::SmoothPixmapTransform, false);   // nearest-neighbor, giữ pixel
        p.drawPixmap(potSkinRect(cm), m_potPm);
    }

    if (!m_plant) {   // chậu trống: gợi ý bấm để gieo hạt
        ui::theme::drawChip(p, QPoint(sr.center().x(), sr.top() + sr.height() * 3 / 4),
                            QStringLiteral("+ Plant"), rect());
        return;
    }

    p.setRenderHint(QPainter::SmoothPixmapTransform, false);   // nearest-neighbor, giữ pixel
    const QPixmap pm = spriteFor(*m_plant);
    if (!pm.isNull()) p.drawPixmap(sr, pm);

    // Sâu: toạ độ chuẩn hoá 0..1 theo vùng sprite
    const int iconScale = qMax(2, sr.width() / 100);
    const QPixmap bug = ui::theme::icon(QStringLiteral("bug"), iconScale);
    for (const pg::Pest& pest : m_plant->pests()) {
        p.drawPixmap(sr.x() + int(pest.x * sr.width()) - bug.width() / 2,
                     sr.y() + int(pest.y * sr.height()) - bug.height() / 2, bug);
    }
}

void GameView::mousePressEvent(QMouseEvent* e) {
    if (!m_potEnabled || e->button() != Qt::LeftButton) return QWidget::mousePressEvent(e);

    const ui::CoverMap cm = m_bg.map(size());
    const QRect sr = spriteRect(cm);
    const QPointF pos = e->position();

    if (m_plant) {   // sâu ưu tiên (con nằm trên cùng được thử trước)
        const int iconScale = qMax(2, sr.width() / 100);
        const double half = 6 * iconScale + 6;
        const auto& pests = m_plant->pests();
        for (int i = int(pests.size()) - 1; i >= 0; --i) {
            const QPointF c(sr.x() + pests[i].x * sr.width(), sr.y() + pests[i].y * sr.height());
            if (std::abs(pos.x() - c.x()) <= half && std::abs(pos.y() - c.y()) <= half) {
                emit pestClicked(i);
                return;
            }
        }
    }
    if (potArea(cm).contains(pos.toPoint())) {
        if (m_plant) emit plantClicked();
        else         emit emptyPotClicked();
    }
}

void GameView::mouseMoveEvent(QMouseEvent* e) {
    if (m_potEnabled && potArea(m_bg.map(size())).contains(e->position().toPoint()))
        setCursor(Qt::PointingHandCursor);
    else
        unsetCursor();
    QWidget::mouseMoveEvent(e);
}
