#include "SlotWidget.h"
#include <QHash>
#include <QMouseEvent>
#include <QPainter>
#include <algorithm>
#include <cmath>
#include "core/PlantQuery.h"

namespace {

// Cache sprite 32x32. Cây héo: tô tông xám nâu bằng code (không cần asset riêng).
const QPixmap& spritePixmap(const QString& path, bool withered) {
    static QHash<QString, QPixmap> cache;
    const QString key = withered ? path + "#withered" : path;
    auto it = cache.find(key);
    if (it != cache.end()) return it.value();

    QPixmap pm(path);
    if (withered && !pm.isNull()) {
        QPixmap tinted(pm.size());
        tinted.fill(Qt::transparent);
        QPainter tp(&tinted);
        tp.drawPixmap(0, 0, pm);
        tp.setCompositionMode(QPainter::CompositionMode_SourceAtop);
        tp.fillRect(tinted.rect(), QColor(110, 85, 55, 175));
        tp.end();
        pm = tinted;
    }
    return cache.insert(key, pm).value();
}

} // namespace

SlotWidget::SlotWidget(const pg::Garden* garden, int index, QWidget* parent)
    : QWidget(parent), m_garden(garden), m_index(index) {
    setMinimumSize(140, 200);
    setCursor(Qt::PointingHandCursor);
}

void SlotWidget::setSelected(bool selected) {
    if (m_selected == selected) return;
    m_selected = selected;
    update();
}

SlotWidget::State SlotWidget::state() const {
    const int unlocked = m_garden->unlockedCount();
    if (m_index > unlocked) return State::Locked;
    if (m_index == unlocked) return State::NextToUnlock;
    return m_garden->slot(m_index).empty() ? State::Empty : State::Planted;
}

const pg::Plant* SlotWidget::plant() const {
    return m_garden->slot(m_index).plant();
}

QRect SlotWidget::potRect() const {
    const int w = static_cast<int>(width() * 0.6);
    return QRect((width() - w) / 2, height() - 40, w, 26);
}

QRect SlotWidget::spriteRect() const {
    const int availW = width() - 24;
    const int availH = height() - 24 - 46 - 8;                 // trừ tên + chậu
    int side = std::min(availW, availH);
    side = std::max(32, side / 32 * 32);                       // nguyên lần 32 => pixel sắc nét
    const int potTop = height() - 46;
    return QRect((width() - side) / 2, potTop - side + 10, side, side);
}

void SlotWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const State st = state();

    // --- Nền ô ---
    const QRectF card = QRectF(rect()).adjusted(3, 3, -3, -3);
    p.setBrush(QColor(255, 255, 255, st == State::Locked ? 50 : 80));
    p.setPen(QPen(QColor("#2e5d46"), m_selected ? 4 : 1.5));
    p.drawRoundedRect(card, 14, 14);

    QFont f = font();
    f.setPixelSize(15);
    f.setBold(true);
    p.setFont(f);
    p.setPen(QColor("#2e5d46"));

    // --- Ô khóa / ô kế tiếp có thể mở ---
    if (st == State::Locked || st == State::NextToUnlock) {
        const QPoint c(width() / 2, height() / 2 - 20);
        p.setPen(QPen(QColor("#5b6b62"), 4));
        p.setBrush(Qt::NoBrush);
        p.drawArc(QRect(c.x() - 11, c.y() - 30, 22, 28), 0, 180 * 16);   // quai khóa
        p.setBrush(QColor(st == State::Locked ? "#8d9a93" : "#d9a441"));
        p.setPen(QPen(QColor("#5b6b62"), 2));
        p.drawRoundedRect(QRect(c.x() - 18, c.y() - 8, 36, 28), 5, 5);     // thân khóa

        p.setPen(QColor("#2e5d46"));
        if (st == State::NextToUnlock) {
            const int price = m_garden->nextSlotPrice();
            p.drawText(QRect(0, c.y() + 30, width(), 24), Qt::AlignCenter, "Unlock slot");
            p.drawText(QRect(0, c.y() + 54, width(), 24), Qt::AlignCenter,
                       QString("%1 coins").arg(price));
        } else {
            p.drawText(QRect(0, c.y() + 30, width(), 24), Qt::AlignCenter, "Locked");
        }
        return;
    }

    // --- Chậu (dùng chung cho ô trống và ô có cây) ---
    const QRect pot = potRect();
    p.setPen(QPen(QColor("#7a4a26"), 2));
    p.setBrush(QColor("#a8693a"));
    p.drawRoundedRect(QRect(pot.x() + 6, pot.y() + 8, pot.width() - 12, pot.height() - 8), 5, 5);
    p.setBrush(QColor("#c98652"));
    p.drawRoundedRect(QRect(pot.x(), pot.y(), pot.width(), 10), 4, 4);   // viền chậu

    if (st == State::Empty) {
        p.setPen(QColor("#2e5d46"));
        p.drawText(QRect(0, height() / 2 - 40, width(), 30), Qt::AlignCenter, "+ Plant");
        return;
    }

    // --- Cây ---
    const pg::Plant* pl = plant();
    const QRect sr = spriteRect();
    const QPixmap& pm = spritePixmap(
        QString::fromStdString(pg::framePath(pl->species(), pl->frameIndex())), pl->isWithered());
    p.setRenderHint(QPainter::SmoothPixmapTransform, false);   // nearest-neighbor
    if (!pm.isNull()) p.drawPixmap(sr, pm);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    // Sâu: tọa độ chuẩn hóa 0..1 theo vùng sprite
    for (const pg::Pest& pest : pl->pests()) {
        const QPointF c(sr.x() + pest.x * sr.width(), sr.y() + pest.y * sr.height());
        p.setPen(QPen(QColor("#3a1616"), 1.5));
        p.setBrush(QColor("#8c3b3b"));
        p.drawEllipse(c, 8, 6);
        p.setBrush(QColor("#3a1616"));
        p.drawEllipse(c + QPointF(6, -1), 3.5, 3.5);               // đầu
    }

    // Tên cây
    p.setPen(QColor("#2e5d46"));
    p.drawText(QRect(0, 8, width(), 24), Qt::AlignCenter,
               QString::fromStdString(pl->species().displayName));

    // Huy hiệu
    QString badge;
    QColor  badgeColor;
    if (pl->isWithered())                { badge = "Withered"; badgeColor = QColor("#8a6d4a"); }
    else if (pg::readyToHarvest(*pl))    { badge = "Ready!";   badgeColor = QColor("#3fa66b"); }
    if (!badge.isEmpty()) {
        f.setPixelSize(12);
        p.setFont(f);
        const QRect b(width() / 2 - 40, 34, 80, 20);
        p.setPen(Qt::NoPen);
        p.setBrush(badgeColor);
        p.drawRoundedRect(b, 10, 10);
        p.setPen(Qt::white);
        p.drawText(b, Qt::AlignCenter, badge);
    }
}

void SlotWidget::mousePressEvent(QMouseEvent* e) {
    if (e->button() != Qt::LeftButton) return;

    // Bấm trúng con sâu thì gỡ sâu, không chọn ô
    if (state() == State::Planted) {
        const QRect sr = spriteRect();
        const auto& pests = plant()->pests();
        for (int i = static_cast<int>(pests.size()) - 1; i >= 0; --i) {
            const QPointF c(sr.x() + pests[i].x * sr.width(), sr.y() + pests[i].y * sr.height());
            if (std::hypot(e->position().x() - c.x(), e->position().y() - c.y()) <= 14.0) {
                emit pestClicked(m_index, i);
                return;
            }
        }
    }
    emit clicked(m_index);
}
