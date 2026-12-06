#include "QuestOverlay.h"
#include <QAbstractButton>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QVBoxLayout>
#include <algorithm>
#include "PixelTheme.h"
#include "PixelWidgets.h"
#include "QuestCommon.h"

namespace ui {
using namespace theme;

namespace {

QLabel* makeLabel(const QString& text, int px, const QColor& color, bool bold = true,
                  Qt::Alignment al = Qt::AlignLeft | Qt::AlignVCenter) {
    auto* l = new QLabel(text);
    l->setFont(theme::font(px, bold));
    l->setAlignment(al);
    l->setStyleSheet(QStringLiteral("color:%1;background:transparent;").arg(color.name()));
    return l;
}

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
        const QRect inner = drawPanel(p, rect(), fill);           // khung pixel + nen theo trang thai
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
        drawSegmentBar(p, bar, fraction, m_complete ? kHeaderGreen : kBarWater, std::clamp(m_target, 1, 10));
        p.setFont(theme::font(13, true));
        p.setPen(kText);
        p.drawText(QRect(width() - kTextW + 10, 0, kTextW - 10, height()), Qt::AlignVCenter | Qt::AlignLeft,
                   QStringLiteral("%1/%2").arg(m_progress).arg(m_target));
    }

private:
    int  m_progress = 0, m_target = 1;
    bool m_complete = false;
};

} // namespace

// Mot dong nhiem vu: icon | tieu de + thanh tien do + phan thuong | nut Claim
class QuestRow : public QWidget {
public:
    explicit QuestRow(QWidget* parent = nullptr) : QWidget(parent) {
        setFixedHeight(92);
        auto* row = new QHBoxLayout(this);
        row->setContentsMargins(14, 8, 14, 10);
        row->setSpacing(14);

        m_icon = new QLabel;
        m_icon->setFixedSize(52, 52);
        m_icon->setAlignment(Qt::AlignCenter);
        m_icon->setStyleSheet(QStringLiteral("background:transparent;"));

        auto* col = new QVBoxLayout;
        col->setSpacing(3);
        m_title = makeLabel(QString(), 16, kText);
        m_progress = new QuestProgress;
        m_reward = makeLabel(QString(), 12, kText, false);
        col->addStretch(1);
        col->addWidget(m_title);
        col->addWidget(m_progress);
        col->addWidget(m_reward);
        col->addStretch(1);

        m_claim = new ClaimButton;

        row->addWidget(m_icon);
        row->addLayout(col, 1);
        row->addWidget(m_claim, 0, Qt::AlignVCenter);
    }

    QAbstractButton* claimButton() const { return m_claim; }

    void setQuest(const pg::Quest& q) {
        if (m_shownType != static_cast<int>(q.type)) {                 // chi nap anh khi doi loai nhiem vu
            m_icon->setPixmap(quest::iconFor(q.type, 48));
            m_shownType = static_cast<int>(q.type);
        }
        m_title->setText(quest::title(q));
        m_progress->set(q.progress, q.target, q.done());
        m_reward->setText(QStringLiteral("Reward: ") + quest::rewardText(q));
        m_claim->setState(q.claimed ? ClaimState::Claimed : (q.claimable() ? ClaimState::Ready : ClaimState::Locked));
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        drawPanel(p, rect().adjusted(0, 0, 0, -2), kPanelFill);
    }

private:
    QLabel*        m_icon = nullptr;
    QLabel*        m_title = nullptr;
    QuestProgress* m_progress = nullptr;
    QLabel*        m_reward = nullptr;
    ClaimButton*   m_claim = nullptr;
    int            m_shownType = -1;
};

QuestOverlay::QuestOverlay(QWidget* parent) : QWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);

    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);

    m_panel = new PixelPanel;
    m_panel->setHeader(QStringLiteral("Daily Quests"), kHeaderGreen,
                      QStringLiteral(":/assets/ui/quest/quest_header.png"));   // thiếu ảnh => tự dùng icon lá
    m_panel->setFill(kPanelPale);
    m_panel->setFixedSize(560, 470);
    outer->addWidget(m_panel, 0, Qt::AlignCenter);

    QVBoxLayout* v = m_panel->body();
    v->setSpacing(10);

    auto* info = new QHBoxLayout;
    info->addWidget(makeLabel(QStringLiteral("New quests every day at 00:00"), 12, kText, false), 1);
    m_reset = makeLabel(QString(), 13, kText, true, Qt::AlignRight | Qt::AlignVCenter);
    info->addWidget(m_reset);
    v->addLayout(info);

    for (int i = 0; i < pg::DailyQuests::kCount; ++i) {
        auto* row = new QuestRow;
        m_rows[static_cast<std::size_t>(i)] = row;
        connect(row->claimButton(), &QAbstractButton::clicked, this, [this, i] { emit claimClicked(i); });
        v->addWidget(row);
    }
    v->addStretch(1);

    auto* bottom = new QHBoxLayout;
    bottom->addStretch(1);
    auto* close = new PixelButton(QStringLiteral("Close"), PixelButton::Style::Primary);
    close->setFixedSize(110, 38);
    connect(close, &QAbstractButton::clicked, this, &QuestOverlay::closeRequested);
    bottom->addWidget(close);
    v->addLayout(bottom);
}

void QuestOverlay::setQuests(const pg::DailyQuests& quests) {
    for (int i = 0; i < pg::DailyQuests::kCount; ++i)
        m_rows[static_cast<std::size_t>(i)]->setQuest(quests.at(i));
    m_reset->setText(QStringLiteral("Resets in ") + quest::resetText());
}

void QuestOverlay::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), QColor(0, 0, 0, 105));
}

void QuestOverlay::mousePressEvent(QMouseEvent* e) {
    if (!m_panel->geometry().contains(e->pos())) emit closeRequested();   // bam ra ngoai khung: dong
    e->accept();
}

void QuestOverlay::keyPressEvent(QKeyEvent* e) {
    if (e->key() == Qt::Key_Escape) emit closeRequested();
    else QWidget::keyPressEvent(e);
}

} // namespace ui
