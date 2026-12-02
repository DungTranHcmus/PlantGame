#include "SlotSelectScreen.h"
#include "PixelTheme.h"
#include "PixelWidgets.h"
#include <QMouseEvent>
#include <QPainter>
#include <array>
#include "core/Garden.h"
#include "core/PlantQuery.h"

namespace ui {
using namespace theme;

namespace {

// Vị trí 5 chậu trên ảnh bg_slots.png (1376x768), đơn vị pixel của ảnh gốc: x, y, rộng, cao.
// Thứ tự = thứ tự slot: kệ trên (trái, phải) -> kệ dưới (trái, phải) -> chậu trên tủ sách.
// Đổi ảnh nền khác kích thước/bố cục thì chỉnh bảng này.
const std::array<QRectF, pg::cfg::kMaxSlots> kHotspots = {{
    {455, 90, 75, 72},
    {660, 88, 92, 74},
    {435, 218, 78, 64},
    {562, 202, 85, 80},
    {562, 312, 78, 106},
}};

} // namespace

SlotSelectScreen::SlotSelectScreen(const pg::Garden* garden, QWidget* parent)
    : QWidget(parent), m_garden(garden) {
    m_bg.load(QStringLiteral(":/assets/ui/bg_slots.png"));
    setMouseTracking(true);
    setMinimumSize(480, 270);

    auto* logout = new PixelButton(QStringLiteral("Log out"), PixelButton::Style::Secondary, this);
    logout->setFixedSize(130, 44);
    logout->move(16, 16);
    connect(logout, &QAbstractButton::clicked, this, &SlotSelectScreen::logoutRequested);
}

SlotSelectScreen::State SlotSelectScreen::stateOf(int index) const {
    const int unlocked = m_garden->unlockedCount();
    if (index > unlocked)  return State::Locked;
    if (index == unlocked) return State::NextToUnlock;
    return m_garden->slot(index).empty() ? State::Empty : State::Planted;
}

QRect SlotSelectScreen::hotspot(int index, const CoverMap& cm) const {
    return cm.toWidget(kHotspots[index]).toAlignedRect();
}

int SlotSelectScreen::hitTest(const QPoint& pos) const {
    const CoverMap cm = m_bg.map(size());
    for (int i = 0; i < pg::cfg::kMaxSlots; ++i)
        if (hotspot(i, cm).contains(pos)) return i;
    return -1;
}

QString SlotSelectScreen::hoverText(int index, State st) const {
    switch (st) {
    case State::Locked:       return QStringLiteral("Locked");
    case State::NextToUnlock: return QStringLiteral("Unlock - %1 coins").arg(m_garden->nextSlotPrice());
    case State::Empty:        return QStringLiteral("Slot %1 - Empty").arg(index + 1);
    case State::Planted:
        return QStringLiteral("Slot %1 - %2").arg(index + 1)
            .arg(QString::fromStdString(m_garden->slot(index).plant()->species().displayName));
    }
    return {};
}

void SlotSelectScreen::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, false);
    m_bg.paint(p, size());
    const CoverMap cm = m_bg.map(size());
    const QRect bounds = rect();

    // Tiêu đề
    {
        const QRect box(width() / 2 - 190, 16, 380, 48);
        const QRect in = drawPanel(p, box);
        p.setFont(theme::font(18, true));
        p.setPen(kText);
        p.drawText(in, Qt::AlignCenter, QStringLiteral("Choose a pot to play"));
    }

    for (int i = 0; i < pg::cfg::kMaxSlots; ++i) {
        const State st = stateOf(i);
        const QRect r = hotspot(i, cm);
        const QPoint top(r.center().x(), r.top() - 6);

        // Chậu chưa mở: phủ tối + ổ khóa
        if (st == State::Locked || st == State::NextToUnlock) {
            p.fillRect(r, QColor(30, 15, 50, st == State::Locked ? 150 : 100));
            const QPixmap lock = icon(QStringLiteral("lock"), 3);
            p.drawPixmap(r.center().x() - lock.width() / 2, r.center().y() - lock.height() / 2, lock);
        }

        // Huy hiệu trạng thái cây (luôn hiện)
        if (st == State::Planted && i != m_hover) {
            const pg::Plant* pl = m_garden->slot(i).plant();
            if (pl->isWithered())
                drawChip(p, top, QStringLiteral("Withered"), bounds, QColor(0xD9, 0xC2, 0xA0));
            else if (pg::readyToHarvest(*pl))
                drawChip(p, top, QStringLiteral("Ready!"), bounds, QColor(0xFF, 0xE0, 0x66));
        }

        // Rê chuột: viền sáng + nhãn
        if (i == m_hover) {
            p.fillRect(r, QColor(255, 255, 255, 45));
            const QColor edge(0xFF, 0xE0, 0x66);
            constexpr int t = 4;
            p.fillRect(QRect(r.left(), r.top(), r.width(), t), edge);
            p.fillRect(QRect(r.left(), r.bottom() - t + 1, r.width(), t), edge);
            p.fillRect(QRect(r.left(), r.top(), t, r.height()), edge);
            p.fillRect(QRect(r.right() - t + 1, r.top(), t, r.height()), edge);
            drawChip(p, top, hoverText(i, st), bounds);
        }
    }
}

void SlotSelectScreen::mouseMoveEvent(QMouseEvent* e) {
    const int h = hitTest(e->position().toPoint());
    if (h != m_hover) {
        m_hover = h;
        setCursor(h >= 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
        update();
    }
}

void SlotSelectScreen::mousePressEvent(QMouseEvent* e) {
    if (e->button() != Qt::LeftButton) return;
    const int h = hitTest(e->position().toPoint());
    if (h >= 0) emit slotClicked(h);
}

void SlotSelectScreen::leaveEvent(QEvent* e) {
    m_hover = -1;
    unsetCursor();
    update();
    QWidget::leaveEvent(e);
}

} // namespace ui
