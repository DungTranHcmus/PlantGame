#include "QuestBar.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include "QuestCommon.h"
#include "UiScale.h"

namespace ui {
namespace {

// Style rieng cua thanh (style cua widget luon thang style ke thua tu MainWindow)
const char* kStyle = R"(
    QFrame#questBar {
        background: #2f9a6b;
        border: 3px solid #2e5d46; border-radius: 10px;
    }
    QFrame#questBar:hover { background: #38ad7b; }
    QLabel#barTitle { color: white; font-size: 15px; font-weight: bold; background: transparent; border: none; }
    QLabel#barReset { color: #d6f8e8; font-size: 11px; background: transparent; border: none; }
    QLabel#barIcon  { background: transparent; border: none; }
    QLabel#barBadge {
        background: #F5B918; color: #4a3300;
        border: 2px solid #8a5f00; border-radius: 9px;
        font-size: 11px; font-weight: bold;
    }
)";

} // namespace

QuestBar::QuestBar(QWidget* parent) : QFrame(parent) {
    setObjectName("questBar");
    setStyleSheet(QString::fromUtf8(kStyle));
    setAttribute(Qt::WA_Hover);
    setCursor(Qt::PointingHandCursor);
    setToolTip(QStringLiteral("Click to open Daily Quests"));
    setFixedHeight(38);

    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(10, 4, 10, 4);
    row->setSpacing(8);

    auto* icon = new QLabel;
    icon->setObjectName("barIcon");
    icon->setFixedSize(24, 24);
    icon->setPixmap(quest::headerIcon(24));

    auto* title = new QLabel(QStringLiteral("Daily Quests"));
    title->setObjectName("barTitle");

    m_badge = new QLabel;
    m_badge->setObjectName("barBadge");
    m_badge->setFixedSize(20, 20);
    m_badge->setAlignment(Qt::AlignCenter);
    m_badge->hide();

    m_reset = new QLabel;
    m_reset->setObjectName("barReset");

    row->addWidget(icon);
    row->addWidget(title);
    row->addStretch(1);
    row->addWidget(m_badge);
    row->addWidget(m_reset);

    // Chu/anh khong nhan chuot: bam dau tren thanh cung tinh la bam thanh
    for (QLabel* l : {icon, title, m_badge, m_reset}) l->setAttribute(Qt::WA_TransparentForMouseEvents);
}

void QuestBar::setUiScale(double s) {
    setStyleSheet(scaleQss(QString::fromUtf8(kStyle), s));
}

void QuestBar::setQuests(const pg::DailyQuests& quests) {
    const int ready = quest::claimableCount(quests);
    m_badge->setVisible(ready > 0);
    m_badge->setText(QString::number(ready));
    m_reset->setText(quest::resetText());
}

void QuestBar::mouseReleaseEvent(QMouseEvent* e) {
    if (e->button() == Qt::LeftButton && rect().contains(e->pos())) emit clicked();
    QFrame::mouseReleaseEvent(e);
}

} // namespace ui
