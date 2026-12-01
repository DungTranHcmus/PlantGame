#include "MainWindow.h"
#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QMessageBox>
#include <QPixmap>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>
#include <cmath>
#include "core/PlantFactory.h"
#include "core/PlantQuery.h"
#include "ui/GameView.h"
#include "ui/SlotWidget.h"

namespace {

constexpr const char* kFertilizerId = "fertilizer";
constexpr int         kStartFertilizer = 3;   // tạm: khi chưa có Shop thì tặng sẵn vài bao phân
constexpr const char* kDefaultTip = "Take care of your plants!";
constexpr int         kSideCardWidth = 240;   // chiều rộng thẻ ở cột trái/phải

// Thẻ HUD: khung bo góc + (tuỳ chọn) tiêu đề + vùng nội dung xếp dọc.
struct Card {
    QFrame*      frame;
    QVBoxLayout* body;
};

Card makeCard(const QString& title = {}) {
    auto* f = new QFrame;
    f->setObjectName("card");
    auto* body = new QVBoxLayout(f);
    body->setContentsMargins(12, 8, 12, 10);
    body->setSpacing(6);
    if (!title.isEmpty()) {
        auto* t = new QLabel(title);
        t->setObjectName("cardTitle");
        body->addWidget(t);
    }
    return {f, body};
}

QProgressBar* makeBar(const QString& name) {
    auto* b = new QProgressBar;
    b->setObjectName(name);
    b->setRange(0, 100);
    b->setFormat("%v%");
    b->setFixedHeight(16);
    return b;
}

// Một dòng "Nhãn  [thanh]" cho thẻ chỉ số
QWidget* statRow(const QString& text, QProgressBar* bar) {
    auto* w = new QWidget;
    auto* row = new QHBoxLayout(w);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(8);
    auto* label = new QLabel(text);
    label->setObjectName("statLabel");
    label->setFixedWidth(64);
    row->addWidget(label);
    row->addWidget(bar, 1);
    return w;
}

QString stageName(pg::Stage s) {
    switch (s) {
        case pg::Stage::Seed:     return "Seed";
        case pg::Stage::Sprout:   return "Sprout";
        case pg::Stage::Grown:    return "Growing";
        case pg::Stage::Mature:   return "Mature";
        case pg::Stage::Withered: return "Withered";
    }
    return {};
}

} // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Plant Game");
    resize(1024, 640);
    setMinimumSize(900, 600);

    // Ván mới (tạm, đến khi có đăng ký/SaveManager): 1 slot, 1 cây củ cải, vài bao phân
    m_player.garden().slot(0).plantSeed(pg::PlantFactory::create(pg::starterCropId()));
    m_player.inventory().add(kFertilizerId, kStartFertilizer);

    // Bố cục lưới 3x3: góc là thẻ HUD, hàng giữa (cả 3 cột) là 5 ô vườn
    auto* central = new GameView;
    auto* root = new QGridLayout(central);
    root->setContentsMargins(14, 12, 14, 12);
    root->setHorizontalSpacing(12);
    root->setVerticalSpacing(8);
    root->setColumnStretch(1, 1);
    root->setRowStretch(1, 1);

    auto* topLeft = new QVBoxLayout;
    topLeft->setSpacing(8);
    topLeft->addWidget(buildProfileCard());
    topLeft->addWidget(buildCoinCard(), 0, Qt::AlignLeft);
    topLeft->addStretch(1);
    root->addLayout(topLeft, 0, 0, Qt::AlignTop);

    root->addWidget(buildHealthCard(), 0, 1, Qt::AlignTop | Qt::AlignHCenter);

    auto* topRight = new QVBoxLayout;
    topRight->setSpacing(8);
    topRight->addWidget(buildStatsCard());
    topRight->addWidget(buildToolsCard());
    topRight->addStretch(1);
    root->addLayout(topRight, 0, 2, Qt::AlignTop);

    root->addWidget(buildSlotRow(central), 1, 0, 1, 3);

    root->addWidget(buildIconBar(), 2, 0, Qt::AlignBottom | Qt::AlignLeft);
    root->addWidget(buildActionRow(), 2, 1, Qt::AlignBottom | Qt::AlignHCenter);
    root->addWidget(buildMessageCard(), 2, 2, Qt::AlignBottom | Qt::AlignRight);
    setCentralWidget(central);

    setStyleSheet(R"(
        QLabel { font-size: 14px; color: #2e5d46; }
        QFrame#card {
            background: rgba(200, 236, 214, 235);
            border: 3px solid #2e5d46; border-radius: 10px;
        }
        QLabel#cardTitle { font-size: 16px; font-weight: bold; }
        QLabel#statLabel { font-size: 13px; }
        QLabel#hint, QLabel#message { font-size: 12px; }
        QLabel#coins  { font-size: 18px; font-weight: bold; color: #9a6b00; }
        QLabel#avatar {
            background: rgba(255, 255, 255, 170);
            border: 2px solid #2e5d46; border-radius: 8px;
        }

        QPushButton {
            background: #5fb38a; color: white; font-size: 16px; font-weight: bold;
            border: 2px solid #2e5d46; border-radius: 10px; padding: 8px 14px;
        }
        QPushButton:hover    { background: #74c79c; }
        QPushButton:disabled { background: #a9c4b6; border-color: #7d9a8b; color: #eef5f0; }

        QPushButton#iconBtn {
            background: #e8f8ee; color: #2e5d46; font-size: 12px; padding: 4px;
        }
        QPushButton#iconBtn:hover { background: #ffffff; }

        QPushButton#waterBtn     { background: #5fb3d9; }
        QPushButton#waterBtn:hover     { background: #79c4e6; }
        QPushButton#fertilizeBtn { background: #c98652; }
        QPushButton#fertilizeBtn:hover { background: #d99a68; }
        QPushButton#harvestBtn   { background: #3fa66b; }
        QPushButton#harvestBtn:hover   { background: #52bb7e; }
        QPushButton#waterBtn:disabled, QPushButton#fertilizeBtn:disabled,
        QPushButton#harvestBtn:disabled {
            background: #a9c4b6; border-color: #7d9a8b; color: #eef5f0;
        }

        QProgressBar {
            border: 2px solid #2e5d46; border-radius: 8px;
            text-align: center; background: white; color: #1f3d2e; font-size: 11px;
        }
        QProgressBar::chunk { border-radius: 6px; background: #5fb38a; }
        QProgressBar#waterBar::chunk    { background: #5fb3d9; }
        QProgressBar#nutrientBar::chunk { background: #c98652; }
        QProgressBar#healthBar::chunk   { background: #e0636b; }
        QProgressBar#growthBar::chunk   { background: #8fcf5a; }
        QProgressBar#xpBar::chunk       { background: #e3b43c; }
        QComboBox { font-size: 13px; padding: 2px 8px; }
    )");

    // Thông báo tự về lời nhắc mặc định sau 6 giây
    m_messageTimer.setSingleShot(true);
    connect(&m_messageTimer, &QTimer::timeout, this, [this] { m_messageLabel->setText(kDefaultTip); });

    connect(&m_timer, &QTimer::timeout, this, &MainWindow::onTick);
    m_timer.start(1000);

    selectSlot(0);
    announce("Welcome! Water your plant and harvest when it is ready.");
}

// ============================ Dựng UI (các thẻ HUD) ============================

QWidget* MainWindow::buildProfileCard() {
    Card c = makeCard();
    c.frame->setFixedWidth(kSideCardWidth);

    auto* row = new QHBoxLayout;
    row->setSpacing(10);

    // Avatar tạm: khung cuối của cây khởi đầu (thay bằng ảnh người chơi sau)
    auto* avatar = new QLabel;
    avatar->setObjectName("avatar");
    avatar->setFixedSize(52, 52);
    avatar->setAlignment(Qt::AlignCenter);
    if (const pg::SpeciesInfo* sp = pg::PlantFactory::find(pg::starterCropId())) {
        QPixmap pm(QString::fromStdString(pg::framePath(*sp, sp->frameCount - 1)));
        if (!pm.isNull())
            avatar->setPixmap(pm.scaled(44, 44, Qt::KeepAspectRatio, Qt::FastTransformation));
    }
    row->addWidget(avatar);

    auto* col = new QVBoxLayout;
    col->setSpacing(4);
    auto* nameRow = new QHBoxLayout;
    m_nameLabel = new QLabel(QString::fromStdString(m_player.username()));
    m_nameLabel->setObjectName("cardTitle");
    m_levelLabel = new QLabel;
    nameRow->addWidget(m_nameLabel);
    nameRow->addStretch(1);
    nameRow->addWidget(m_levelLabel);
    m_xpBar = makeBar("xpBar");
    col->addLayout(nameRow);
    col->addWidget(m_xpBar);
    row->addLayout(col, 1);

    c.body->addLayout(row);
    return c.frame;
}

QWidget* MainWindow::buildCoinCard() {
    Card c = makeCard();
    c.frame->setFixedWidth(150);
    m_coinLabel = new QLabel;
    m_coinLabel->setObjectName("coins");
    c.body->addWidget(m_coinLabel);
    return c.frame;
}

QWidget* MainWindow::buildHealthCard() {
    Card c = makeCard();
    c.frame->setFixedWidth(300);
    m_healthBar = makeBar("healthBar");
    c.body->addWidget(statRow("Health", m_healthBar));
    return c.frame;
}

QWidget* MainWindow::buildStatsCard() {
    Card c = makeCard();
    c.frame->setFixedWidth(kSideCardWidth);

    m_plantTitle = new QLabel;
    m_plantTitle->setObjectName("cardTitle");
    m_plantInfo = new QLabel;
    m_plantInfo->setObjectName("hint");
    m_plantInfo->setWordWrap(true);
    m_plantInfo->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    m_plantInfo->setMinimumHeight(32);             // giữ chỗ 2 dòng để thẻ không nhảy khi chữ đổi

    m_waterBar = makeBar("waterBar");
    m_nutrientBar = makeBar("nutrientBar");
    m_growthBar = makeBar("growthBar");

    c.body->addWidget(m_plantTitle);
    c.body->addWidget(m_plantInfo);
    c.body->addWidget(statRow("Water", m_waterBar));
    c.body->addWidget(statRow("Nutrient", m_nutrientBar));
    c.body->addWidget(statRow("Growth", m_growthBar));
    return c.frame;
}

QWidget* MainWindow::buildToolsCard() {
    Card c = makeCard();
    c.frame->setFixedWidth(kSideCardWidth);

    auto* row = new QHBoxLayout;
    row->setSpacing(8);

    m_shovelBtn = new QPushButton("Shovel");
    connect(m_shovelBtn, &QPushButton::clicked, this, &MainWindow::doShovel);

    m_speedBox = new QComboBox;
    m_speedBox->addItem("x1", 1.0);
    m_speedBox->addItem("x10", 10.0);
    m_speedBox->addItem("x60", 60.0);
    connect(m_speedBox, &QComboBox::currentIndexChanged, this, [this](int i) {
        m_clock.setTimeScale(m_speedBox->itemData(i).toDouble());   // tua nhanh để demo
    });

    row->addWidget(m_shovelBtn);
    row->addStretch(1);
    row->addWidget(new QLabel("Speed"));
    row->addWidget(m_speedBox);
    c.body->addLayout(row);
    return c.frame;
}

QWidget* MainWindow::buildSlotRow(QWidget* parent) {
    auto* holder = new QWidget(parent);
    auto* row = new QHBoxLayout(holder);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(12);
    for (int i = 0; i < pg::cfg::kMaxSlots; ++i) {
        auto* w = new SlotWidget(&m_player.garden(), i, holder);
        connect(w, &SlotWidget::clicked, this, &MainWindow::onSlotClicked);
        connect(w, &SlotWidget::pestClicked, this, &MainWindow::onPestClicked);
        m_slotWidgets[i] = w;
        row->addWidget(w, 1);
    }
    return holder;
}

QWidget* MainWindow::buildIconBar() {
    Card c = makeCard();
    auto* row = new QHBoxLayout;
    row->setSpacing(8);

    struct IconDef { const char* text; const char* message; };
    const IconDef defs[] = {
        {"Shop",  "Shop is coming soon."},
        {"Bag",   "Bag is coming soon."},
        {"Decor", "Decorate is coming soon."},
        {"Menu",  "Settings are coming soon."},
    };
    for (const IconDef& d : defs) {
        auto* b = new QPushButton(d.text);
        b->setObjectName("iconBtn");
        b->setFixedSize(56, 44);
        const QString msg = d.message;
        connect(b, &QPushButton::clicked, this, [this, msg] { announce(msg); });
        row->addWidget(b);
    }
    c.body->addLayout(row);
    return c.frame;
}

QWidget* MainWindow::buildActionRow() {
    auto* holder = new QWidget;
    auto* row = new QHBoxLayout(holder);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(10);

    m_waterBtn = new QPushButton("Water");
    m_waterBtn->setObjectName("waterBtn");
    m_fertilizeBtn = new QPushButton("Fertilize");
    m_fertilizeBtn->setObjectName("fertilizeBtn");
    m_harvestBtn = new QPushButton("Harvest");
    m_harvestBtn->setObjectName("harvestBtn");

    connect(m_waterBtn, &QPushButton::clicked, this, &MainWindow::doWater);
    connect(m_fertilizeBtn, &QPushButton::clicked, this, &MainWindow::doFertilize);
    connect(m_harvestBtn, &QPushButton::clicked, this, &MainWindow::doHarvest);

    for (QPushButton* b : {m_waterBtn, m_fertilizeBtn, m_harvestBtn}) {
        b->setFixedSize(124, 64);
        row->addWidget(b);
    }
    return holder;
}

QWidget* MainWindow::buildMessageCard() {
    Card c = makeCard();
    c.frame->setFixedWidth(kSideCardWidth);
    m_messageLabel = new QLabel(kDefaultTip);
    m_messageLabel->setObjectName("message");
    m_messageLabel->setWordWrap(true);
    m_messageLabel->setMinimumHeight(36);
    c.body->addWidget(m_messageLabel);
    return c.frame;
}

// ============================ Vòng lặp & hiển thị ============================

void MainWindow::onTick() {
    m_player.garden().advanceAll(m_clock.tick());   // online: rate 1.0, offline = false
    refresh();
}

pg::Plant* MainWindow::selectedPlant() const {
    if (m_selected >= m_player.garden().unlockedCount()) return nullptr;
    return m_player.garden().slot(m_selected).plant();
}

void MainWindow::selectSlot(int index) {
    m_selected = index;
    for (int i = 0; i < static_cast<int>(m_slotWidgets.size()); ++i)
        m_slotWidgets[i]->setSelected(i == index);
    refresh();
}

void MainWindow::refresh() {
    // --- thanh trên ---
    const pg::Progress& pr = m_player.progress();
    m_levelLabel->setText(QString("Lv %1").arg(pr.level));
    if (pr.level >= pg::cfg::kMaxLevel) {
        m_xpBar->setRange(0, 1);
        m_xpBar->setValue(1);
        m_xpBar->setFormat("MAX");
    } else {
        m_xpBar->setRange(0, pg::LevelSystem::xpForNext(pr.level));
        m_xpBar->setValue(pr.xp);
        m_xpBar->setFormat("%v / %m XP");
    }
    m_coinLabel->setText(QString("Coins: %1").arg(m_player.coins()));

    for (SlotWidget* w : m_slotWidgets) w->update();

    // --- bảng chỉ số + nút ---
    const pg::Plant* p = selectedPlant();
    const bool alive = p && !p->isWithered();

    if (!p) {
        const bool unlocked = m_selected < m_player.garden().unlockedCount();
        m_plantTitle->setText(unlocked ? "Empty slot" : "Locked slot");
        m_plantInfo->setText(unlocked ? "Click the slot to plant a seed." : "Unlock it to use it.");
        for (QProgressBar* b : {m_waterBar, m_nutrientBar, m_healthBar, m_growthBar}) b->setValue(0);
    } else {
        m_plantTitle->setText(QString::fromStdString(p->species().displayName));
        QString info = stageName(p->stage());
        if (!p->pests().empty()) info += QString("  |  Pests: %1 (click them!)").arg(p->pests().size());
        if (p->kind() == pg::PlantKind::FruitTree && p->isMature())
            info += pg::readyToHarvest(*p) ? "  |  Fruit ready" : "  |  Fruit regrowing";
        m_plantInfo->setText(info);

        m_waterBar->setValue(static_cast<int>(std::lround(p->water())));
        m_nutrientBar->setValue(static_cast<int>(std::lround(p->nutrient())));
        m_healthBar->setValue(static_cast<int>(std::lround(p->health())));
        m_growthBar->setValue(static_cast<int>(
            std::lround(p->growthProgress() / p->species().growMinutes * 100.0)));
    }

    const int fertilizer = m_player.inventory().count(kFertilizerId);
    m_waterBtn->setEnabled(alive);
    m_fertilizeBtn->setText(QString("Fertilize (%1)").arg(fertilizer));
    m_fertilizeBtn->setEnabled(alive && fertilizer > 0);
    m_harvestBtn->setEnabled(p && pg::readyToHarvest(*p));
    m_shovelBtn->setEnabled(p != nullptr);
}

// ============================ Tương tác ============================

void MainWindow::onSlotClicked(int index) {
    const int unlocked = m_player.garden().unlockedCount();
    if (index < unlocked) {
        selectSlot(index);
        if (m_player.garden().slot(index).empty()) plantSeedInto(index);
    } else if (index == unlocked) {
        unlockNextSlot();
    } else {
        announce("Unlock the previous slot first.");
    }
}

void MainWindow::onPestClicked(int slotIndex, int pestIndex) {
    pg::Plant* p = m_player.garden().slot(slotIndex).plant();
    if (!p || !p->removePest(static_cast<std::size_t>(pestIndex))) return;
    announce(QString("Pest removed! +%1 XP").arg(pg::cfg::kPestRemoveXp),
             m_player.addXp(pg::cfg::kPestRemoveXp));
    refresh();
}

void MainWindow::plantSeedInto(int slotIndex) {
    // Tạm thời mua + gieo thẳng tại đây; khi có Shop/Bag thì hạt sẽ lấy từ Inventory.
    const auto& catalog = pg::speciesCatalog();
    QStringList items;
    for (const pg::SpeciesInfo& s : catalog)
        items << QString("%1 - %2 coins (grows in %3 min)")
                     .arg(QString::fromStdString(s.displayName))
                     .arg(s.seedPrice)
                     .arg(static_cast<int>(s.growMinutes));

    bool ok = false;
    const QString choice = QInputDialog::getItem(
        this, "Plant a seed", QString("You have %1 coins. Choose a seed:").arg(m_player.coins()),
        items, 0, false, &ok);
    if (!ok) return;

    const pg::SpeciesInfo& sp = catalog[static_cast<std::size_t>(items.indexOf(choice))];
    if (!m_player.spendCoins(sp.seedPrice)) {
        announce("Not enough coins for that seed.");
        return;
    }
    m_player.garden().slot(slotIndex).plantSeed(pg::PlantFactory::create(sp.id));
    announce(QString("Planted %1.").arg(QString::fromStdString(sp.displayName)));
    refresh();
}

void MainWindow::unlockNextSlot() {
    const int price = m_player.garden().nextSlotPrice();
    if (QMessageBox::question(this, "Unlock slot", QString("Unlock a new slot for %1 coins?").arg(price))
        != QMessageBox::Yes)
        return;
    if (!m_player.buyNextSlot()) {
        announce("Not enough coins to unlock a slot.");
        return;
    }
    announce("New slot unlocked!");
    selectSlot(m_player.garden().unlockedCount() - 1);
}

void MainWindow::doWater() {
    if (pg::Plant* p = selectedPlant()) p->waterPlant();
    refresh();
}

void MainWindow::doFertilize() {
    pg::Plant* p = selectedPlant();
    if (!p || p->isWithered() || m_player.inventory().count(kFertilizerId) <= 0) return;

    if (p->wouldDieIfFertilized()) {   // lần thứ 4 trong 10 phút => cảnh báo trước khi chết
        const auto answer = QMessageBox::warning(
            this, "Careful!",
            "You fertilized this plant too many times in a short time.\n"
            "Fertilizing again will KILL it. Continue?",
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes) return;
    }
    m_player.inventory().remove(kFertilizerId);
    p->fertilize();
    announce(p->isWithered() ? "The plant died from over-fertilizing..."
                             : "Fertilized: +25% nutrient, growth sped up.");
    refresh();
}

void MainWindow::doHarvest() {
    pg::Plant* p = selectedPlant();
    if (!p) return;
    const pg::HarvestResult r = p->harvest();
    if (!r.success) {
        announce("Not ready to harvest yet.");
        return;
    }
    m_player.addCoins(r.coins);
    const auto rewards = m_player.addXp(r.xp);
    if (r.slotFreed) m_player.garden().slot(m_selected).clear();   // p không dùng sau dòng này
    announce(QString("Harvested! +%1 coins, +%2 XP").arg(r.coins).arg(r.xp), rewards);
    refresh();
}

void MainWindow::doShovel() {
    const pg::Plant* p = selectedPlant();
    if (!p) return;
    if (!p->isWithered()
        && QMessageBox::question(this, "Remove plant", "Remove this plant? You will not get anything back.")
               != QMessageBox::Yes)
        return;
    m_player.garden().slot(m_selected).clear();
    announce("Plant removed.");
    refresh();
}

void MainWindow::announce(const QString& text, const std::vector<pg::LevelReward>& rewards) {
    QString msg = text;
    for (const pg::LevelReward& r : rewards) {
        msg += QString("  Level up! Lv %1: +%2 coins").arg(r.level).arg(r.coins);
        if (!r.itemId.empty()) msg += QString(" + 1 %1").arg(QString::fromStdString(r.itemId));
    }
    m_messageLabel->setText(msg);
    m_messageTimer.start(6000);   // sau 6 giây tự quay về lời nhắc mặc định
}
