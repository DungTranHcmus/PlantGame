#include "AchievementOverlay.h"
#include <QAbstractButton>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollArea>
#include <QString>
#include <QVBoxLayout>
#include <algorithm>
#include <numeric>
#include "PixelTheme.h"
#include "PixelWidgets.h"
#include "QuestWidgets.h"
#include "core/Achievements.h"
#include "core/Player.h"

namespace ui {
using namespace theme;

namespace {

QLabel* makeLabel(const QString& text, int px, const QColor& color, bool bold = true,
                  Qt::Alignment al = Qt::AlignLeft | Qt::AlignVCenter) {
    auto* l = new QLabel(text);
    l->setFont(theme::font(px, bold));
    l->setAlignment(al);
    l->setStyleSheet(QStringLiteral("background:transparent;color:%1;").arg(color.name()));
    return l;
}

// Icon: assets/ui/achievement/<id>.png neu co, khong thi icon ve bang code (PixelIcons)
QPixmap iconFor(const QString& id, int size) {
    QPixmap pm(QStringLiteral(":/assets/ui/achievement/%1.png").arg(id));
    if (pm.isNull()) {
        const char* fallback = "leaf";
        if (id == QLatin1String("green_thumb"))      fallback = "sprout";
        else if (id == QLatin1String("master_gardener")) fallback = "leaf";
        else if (id.startsWith(QLatin1String("bug_")))   fallback = "bug";
        else if (id == QLatin1String("landowner"))       fallback = "can";
        else if (id == QLatin1String("full_garden"))     fallback = "sun";
        pm = theme::icon(QString::fromLatin1(fallback), 3);
    }
    return pm.scaled(size, size, Qt::KeepAspectRatio, Qt::FastTransformation);   // giu net pixel
}

constexpr int kRowHeight = 92;

const char* kScrollQss = R"(
    QScrollArea { background: transparent; border: none; }
    QScrollArea > QWidget > QWidget { background: transparent; }
    QScrollBar:vertical { background: rgba(46, 93, 70, 45); width: 10px; border-radius: 5px; margin: 0; }
    QScrollBar::handle:vertical { background: #2e5d46; border-radius: 5px; min-height: 28px; }
    QScrollBar::handle:vertical:hover { background: #1f9a73; }
    QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; background: none; }
    QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: none; }
)";

} // namespace

// Mot dong thanh tich: icon | ten + thanh tien do + mo ta/phan thuong | nut Claim (giong QuestRow)
class AchievementRow : public QWidget {
public:
    explicit AchievementRow(QWidget* parent = nullptr) : QWidget(parent) {
        setFixedHeight(kRowHeight);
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
        m_info = makeLabel(QString(), 12, kText, false);
        col->addStretch(1);
        col->addWidget(m_title);
        col->addWidget(m_progress);
        col->addWidget(m_info);
        col->addStretch(1);

        m_claim = new ClaimButton;

        row->addWidget(m_icon);
        row->addLayout(col, 1);
        row->addWidget(m_claim, 0, Qt::AlignVCenter);
    }

    QAbstractButton* claimButton() const { return m_claim; }
    int index() const { return m_index; }

    void setAchievement(int index, const pg::Player& p) {
        const pg::AchievementDef& d = pg::achievementDefs()[static_cast<std::size_t>(index)];
        m_index = index;
        if (m_shownId != d.id) {                                       // chi nap anh khi doi thanh tich
            m_icon->setPixmap(iconFor(QString::fromLatin1(d.id), 48));
            m_shownId = d.id;
        }
        const bool done = p.achievementDone(index);
        const bool claimed = p.achievementClaimed(index);
        m_title->setText(QString::fromLatin1(d.name));
        m_progress->set(p.achievementProgress(index), d.target, done);
        m_info->setText(QStringLiteral("%1  -  +%2 coins, +%3 XP")
                            .arg(QString::fromLatin1(d.desc)).arg(d.rewardCoins).arg(d.rewardXp));
        m_claim->setState(claimed ? ClaimState::Claimed : (done ? ClaimState::Ready : ClaimState::Locked));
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
    QLabel*        m_info = nullptr;
    ClaimButton*   m_claim = nullptr;
    int            m_index = -1;
    std::string    m_shownId;
};

AchievementOverlay::AchievementOverlay(QWidget* parent) : QWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);

    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);

    m_panel = new PixelPanel;
    m_panel->setHeader(QStringLiteral("Achievements"), kHeaderGreen,
                       QStringLiteral(":/assets/ui/achievement/achievement_header.png"));   // thieu anh => tu dung icon la
    m_panel->setFill(kPanelPale);
    m_panel->setFixedSize(560, 540);
    outer->addWidget(m_panel, 0, Qt::AlignCenter);

    QVBoxLayout* v = m_panel->body();
    v->setSpacing(10);

    auto* info = new QHBoxLayout;
    info->addWidget(makeLabel(QStringLiteral("Reach goals to earn rewards"), 12, kText, false), 1);
    m_summary = makeLabel(QString(), 13, kText, true, Qt::AlignRight | Qt::AlignVCenter);
    info->addWidget(m_summary);
    v->addLayout(info);

    // Danh sach cuon duoc: so thanh tich co the nhieu hon so dong vua khung
    m_scroll = new QScrollArea;
    m_scroll->setWidgetResizable(true);
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scroll->setStyleSheet(QString::fromUtf8(kScrollQss));
    auto* list = new QWidget;
    list->setAttribute(Qt::WA_StyledBackground, false);
    auto* listLay = new QVBoxLayout(list);
    listLay->setContentsMargins(0, 0, 4, 0);
    listLay->setSpacing(4);
    for (std::size_t i = 0; i < pg::achievementDefs().size(); ++i) {
        auto* row = new AchievementRow;
        m_rows.push_back(row);
        connect(row->claimButton(), &QAbstractButton::clicked, this, [this, row] { emit claimClicked(row->index()); });
        listLay->addWidget(row);
    }
    listLay->addStretch(1);
    m_scroll->setWidget(list);
    v->addWidget(m_scroll, 1);

    auto* bottom = new QHBoxLayout;
    bottom->addStretch(1);
    auto* close = new PixelButton(QStringLiteral("Close"), PixelButton::Style::Primary);
    close->setFixedSize(110, 38);
    connect(close, &QAbstractButton::clicked, this, &AchievementOverlay::closeRequested);
    bottom->addWidget(close);
    v->addLayout(bottom);
}

void AchievementOverlay::refresh(const pg::Player& player) {
    const int total = static_cast<int>(pg::achievementDefs().size());

    // Cho nhan thuong (0) -> dang lam (1) -> da nhan (2); cung nhom giu thu tu trong bang
    std::vector<int> order(static_cast<std::size_t>(total));
    std::iota(order.begin(), order.end(), 0);
    auto rank = [&player](int i) { return player.achievementClaimed(i) ? 2 : (player.achievementDone(i) ? 0 : 1); };
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return rank(a) < rank(b); });

    int done = 0;
    for (int i = 0; i < total; ++i) if (player.achievementDone(i)) ++done;
    for (std::size_t r = 0; r < m_rows.size() && r < order.size(); ++r)
        m_rows[r]->setAchievement(order[r], player);
    m_summary->setText(QStringLiteral("%1/%2 completed").arg(done).arg(total));
}

void AchievementOverlay::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), QColor(0, 0, 0, 105));
}

void AchievementOverlay::mousePressEvent(QMouseEvent* e) {
    if (!m_panel->geometry().contains(e->pos())) emit closeRequested();   // bam ra ngoai khung: dong
    e->accept();
}

void AchievementOverlay::keyPressEvent(QKeyEvent* e) {
    if (e->key() == Qt::Key_Escape) emit closeRequested();
    else QWidget::keyPressEvent(e);
}

} // namespace ui
