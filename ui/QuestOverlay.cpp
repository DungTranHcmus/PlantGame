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
#include "QuestWidgets.h"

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
