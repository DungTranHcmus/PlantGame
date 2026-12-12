#pragma once
// Widget dung chung cho man Daily Quests va man Achievements (truoc day nam trong QuestOverlay.cpp):
//   ClaimButton   - nut Claim ve bang code, 3 trang thai Locked / Ready / Claimed
//   QuestProgress - thanh tien do chia o + "2/5"
// Header-only (khong co Q_OBJECT) nen chi can #include.
#include <QAbstractButton>
#include <QFontMetrics>
#include <QPainter>
#include <QPen>
#include <QWidget>
#include <algorithm>
#include "PixelTheme.h"

namespace ui {

// ----------------------------------------------------------------------------
// Nut Claim ve bang code (khong can anh), 3 trang thai:
//   Locked  : nen xam,  chu trang  - nhiem vu chua xong (khong bam duoc)
//   Ready   : nen vang, chu trang  - xong, bam de nhan thuong
//   Claimed : nen xanh, chu trang + dau tich - da nhan
// ----------------------------------------------------------------------------
enum class ClaimState { Locked, Ready, Claimed };

class ClaimButton : public QAbstractButton {
public:
    explicit ClaimButton(QWidget* parent = nullptr) : QAbstractButton(parent) {
        setFixedSize(112, 38);
        setAttribute(Qt::WA_Hover);
        setFocusPolicy(Qt::NoFocus);
        setState(ClaimState::Locked);
    }

    void setState(ClaimState s) {
        m_state = s;
        setEnabled(s == ClaimState::Ready);            // chi trang thai Ready moi bam duoc
        setCursor(s == ClaimState::Ready ? Qt::PointingHandCursor : Qt::ArrowCursor);
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QColor fill, outline;
        QString text = QStringLiteral("Claim");
        switch (m_state) {
            case ClaimState::Ready:   fill = QColor(0xF5, 0xB9, 0x18); outline = QColor(0x8A, 0x5A, 0x00); break;
            case ClaimState::Locked:  fill = QColor(0xA3, 0xB0, 0xB5); outline = QColor(0x4F, 0x5E, 0x64); break;
            case ClaimState::Claimed: fill = QColor(0x3E, 0xCF, 0x4C); outline = QColor(0x14, 0x5C, 0x20);
                                      text = QStringLiteral("Claimed"); break;
        }
        if (m_state == ClaimState::Ready && underMouse()) fill = fill.lighter(112);

        QPainter p(this);
        const QRect inner = theme::drawPanel(p, rect(), fill);           // khung pixel + nen theo trang thai
        const int press = (m_state == ClaimState::Ready && isDown()) ? 1 : 0;

        p.setFont(theme::font(15, true));
        const QFontMetrics fm(p.font());
        const int textW = fm.horizontalAdvance(text);
        const int checkW = m_state == ClaimState::Claimed ? 16 : 0;
        const int gap = checkW ? 6 : 0;
        const int x0 = inner.left() + (inner.width() - (checkW + gap + textW)) / 2;
        const int cy = inner.center().y() + press;

        if (checkW) {                                              // dau tich: vien toi + net trang
            const QPoint tick[3] = {QPoint(x0 + 1, cy), QPoint(x0 + 6, cy + 5), QPoint(x0 + 15, cy - 6)};
            p.setPen(QPen(outline, 5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPolyline(tick, 3);
            p.setPen(QPen(Qt::white, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPolyline(tick, 3);
        }

        const QRect tr(x0 + checkW + gap, inner.top() + press, textW + 2, inner.height());
        p.setPen(outline);                                         // chu trang co vien toi (de doc tren nen sang)
        for (int dx = -1; dx <= 1; ++dx)
            for (int dy = -1; dy <= 1; ++dy)
                if (dx || dy) p.drawText(tr.translated(dx, dy), Qt::AlignVCenter | Qt::AlignLeft, text);
        p.setPen(Qt::white);
        p.drawText(tr, Qt::AlignVCenter | Qt::AlignLeft, text);
    }

private:
    ClaimState m_state = ClaimState::Locked;
};

// Thanh tien do chia o + "2/5"
class QuestProgress : public QWidget {
public:
    QuestProgress() { setFixedHeight(20); }

    void set(int progress, int target, bool complete) {
        m_progress = progress; m_target = std::max(1, target); m_complete = complete;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        constexpr int kTextW = 58;
        const QRect bar(0, 1, width() - kTextW, height() - 2);
        const double fraction = std::clamp(static_cast<double>(m_progress) / m_target, 0.0, 1.0);
        theme::drawSegmentBar(p, bar, fraction, m_complete ? theme::kHeaderGreen : theme::kBarWater, std::clamp(m_target, 1, 10));
        p.setFont(theme::font(13, true));
        p.setPen(theme::kText);
        p.drawText(QRect(width() - kTextW + 10, 0, kTextW - 10, height()), Qt::AlignVCenter | Qt::AlignLeft,
                   QStringLiteral("%1/%2").arg(m_progress).arg(m_target));
    }

private:
    int  m_progress = 0, m_target = 1;
    bool m_complete = false;
};

} // namespace ui
