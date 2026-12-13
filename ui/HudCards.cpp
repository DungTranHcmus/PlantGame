#include "ui/HudCards.h"
#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>
#include <cmath>
#include "core/Plant.h"
#include "core/PlantQuery.h"
#include "ui/CardHelpers.h"
#include "ui/PlateButton.h"
#include "ui/HudScaler.h"
#include "ui/QuestBar.h"
#include "ui/SlideHost.h"

namespace ui {

namespace {
constexpr const char* kDefaultTip = "Take care of your plants!";
constexpr int         kSideCardWidth = 240;
constexpr int         kNotificationMs = 5000;   // thời gian thẻ Notification hiện ra

// 4 nút hành động dạng "tấm bảng" (ảnh trong assets/ui/buttons/). Vùng chữ đo trên từng ảnh:
// {file, chữ từ x0 đến x1 (tỉ lệ chiều rộng ảnh), tâm dọc của chữ (tỉ lệ chiều cao ảnh)}
constexpr PlateSpec kWaterPlate     {"btn_water.png",     0.40, 0.965, 0.47};
constexpr PlateSpec kFertilizePlate {"btn_fertilize.png", 0.40, 0.95,  0.506};
constexpr PlateSpec kHarvestPlate   {"btn_harvest.png",   0.39, 0.965, 0.44};
constexpr PlateSpec kShovelPlate    {"btn_shovel.png",    0.40, 0.985, 0.57};
constexpr int         kActionBtnW = 150;     // cỡ chung của 4 nút (ảnh được giữ tỉ lệ, căn giữa trong khung này)
constexpr int         kActionBtnH = 82;      // muốn nút thấp hơn thì giảm số này

// Nút chỉ có icon (kèm tooltip). Thiếu ảnh => giữ nguyên chữ trên nút.
void setIconOnly(QPushButton* b, const QString& file, int px, const QString& tip) {
    b->setToolTip(tip);
    const QPixmap pm = pixelPixmap(file, px);
    if (pm.isNull()) return;
    b->setText(QString());
    b->setIcon(QIcon(pm));
    b->setIconSize(QSize(px, px));
    b->setProperty("pxIconFile", file);       // để applyUiScale dựng lại icon đúng cỡ mới
    b->setProperty("pxIconPx", px);
}

// Một dòng "[icon] Nhãn  [thanh]" cho thẻ chỉ số
QWidget* statRow(const QString& text, QProgressBar* bar, const QString& iconFile = {}) {
    auto* w = new QWidget;
    auto* row = new QHBoxLayout(w);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(8);
    if (!iconFile.isEmpty()) {
        auto* icon = new QLabel;
        icon->setFixedSize(24, 24);
        icon->setPixmap(pixelPixmap(iconFile, 24));
        icon->setProperty("pxIconFile", iconFile);
        icon->setProperty("pxIconPx", 24);
        row->addWidget(icon);
    }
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

HudCards::HudCards(QObject* parent) : QObject(parent) {}

QWidget* HudCards::buildCoinCard() {
    Card c = makeCard();
    c.frame->setFixedWidth(120);
    c.body->setContentsMargins(10, 6, 10, 6);
    auto* row = new QHBoxLayout;
    row->setSpacing(8);
    auto* coinIcon = new QLabel;
    coinIcon->setFixedSize(28, 28);
    coinIcon->setPixmap(pixelPixmap("quest/quest_coins.png", 28));
    coinIcon->setProperty("pxIconFile", "quest/quest_coins.png");
    coinIcon->setProperty("pxIconPx", 28);
    coinIcon->setToolTip("Coins");
    m_coinLabel = new QLabel;
    m_coinLabel->setObjectName("coins");
    row->addWidget(coinIcon);
    row->addWidget(m_coinLabel, 1);
    c.body->addLayout(row);
    return c.frame;
}

QWidget* HudCards::buildHealthCard() {
    Card c = makeCard();
    c.frame->setFixedWidth(340);                      // rộng hơn như ảnh mẫu
    m_healthBar = makeBar("healthBar");
    c.body->addWidget(statRow("Health", m_healthBar, "icons/ui_health.png"));
    return c.frame;
}

QWidget* HudCards::buildStatsCard() {
    Card c = makeCard();
    c.frame->setFixedWidth(250);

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
    c.body->addWidget(statRow("Water", m_waterBar, "quest/quest_water.png"));
    c.body->addWidget(statRow("Nutrient", m_nutrientBar, "icons/ui_nutrient.png"));
    c.body->addWidget(statRow("Growth", m_growthBar, "icons/ui_growth.png"));
    return c.frame;
}

QWidget* HudCards::buildToolsCard() {
    Card c = makeCard();
    c.frame->setFixedWidth(250);                      // bằng thẻ chỉ số phía trên

    auto* row = new QHBoxLayout;
    row->setSpacing(8);

    m_speedBox = new QComboBox;
    m_speedBox->addItem("x1", 1.0);
    m_speedBox->addItem("x10", 10.0);
    m_speedBox->addItem("x60", 60.0);
    connect(m_speedBox, &QComboBox::currentIndexChanged, this, [this](int i) {
        emit speedChanged(m_speedBox->itemData(i).toDouble());
    });

    row->addWidget(new QLabel("Speed"));
    row->addWidget(m_speedBox);
    row->addStretch(1);
    c.body->addLayout(row);

    m_huntBtn = new QPushButton("Bug Hunt");          // chữ chỉ hiện khi thiếu ảnh icon
    m_huntBtn->setObjectName("iconBtn");
    m_huntBtn->setFixedSize(48, 44);
    setIconOnly(m_huntBtn, "icons/ui_minigame.png", 32, "Bug Hunt");
    connect(m_huntBtn, &QPushButton::clicked, this, &HudCards::huntClicked);
    auto* huntRow = new QHBoxLayout;
    huntRow->addWidget(m_huntBtn);                    // nút Bug Hunt căn trái như ảnh mẫu

    m_indexBtn = new QPushButton("Index");            // chữ chỉ hiện khi thiếu ảnh icon
    m_indexBtn->setObjectName("iconBtn");
    m_indexBtn->setFixedSize(48, 44);
    setIconOnly(m_indexBtn, "icons/ui_index.png", 32, "Index");
    connect(m_indexBtn, &QPushButton::clicked, this, &HudCards::indexClicked);
    huntRow->addWidget(m_indexBtn);                   // album sưu tầm: ngay cạnh Bug Hunt

    m_cameraBtn = new QPushButton("Camera");          // chụp ảnh cây: ngay cạnh Index. Chữ chỉ hiện khi thiếu ảnh icon
    m_cameraBtn->setObjectName("iconBtn");
    m_cameraBtn->setFixedSize(48, 44);
    setIconOnly(m_cameraBtn, "icons/ui_camera.png", 32, "Take a photo of your plant");
    if (m_cameraBtn->icon().isNull()) m_cameraBtn->setFixedSize(76, 44);   // chưa có icon: nới nút cho vừa chữ "Camera"
    connect(m_cameraBtn, &QPushButton::clicked, this, &HudCards::cameraClicked);
    huntRow->addWidget(m_cameraBtn);
    huntRow->addStretch(1);
    c.body->addLayout(huntRow);
    return c.frame;
}

QWidget* HudCards::buildQuestCard() {
    m_questBar = new ui::QuestBar;
    m_questBar->setFixedWidth(kSideCardWidth);
    connect(m_questBar, &ui::QuestBar::clicked, this, &HudCards::questsClicked);
    return m_questBar;
}

QWidget* HudCards::buildIconBar() {
    Card c = makeCard();
    c.body->setContentsMargins(8, 6, 8, 6);          // thanh gọn hơn, vừa khít các nút
    auto* row = new QHBoxLayout;
    row->setSpacing(6);

    struct IconDef { const char* text; const char* message; const char* icon; };   // icon rỗng = nút chữ
    const IconDef defs[] = {
        {"Slots", "",                          "icons/ui_slots.png"},   // quay lại màn chọn chậu
        {"Shop",  "Shop is coming soon.",      "icons/ui_shop.png"},
        {"Bag",   "Bag is coming soon.",       "icons/ui_bag.png"},
    };   // nút Menu (bánh răng) đứng riêng ở góc dưới phải, xem buildMenuButton
    for (const IconDef& d : defs) {
        auto* b = new QPushButton(d.text);
        b->setObjectName("iconBtn");
        const QString msg = d.message;
        if (*d.icon) {
            b->setFixedSize(40, 40);                          // nút vuông nhỏ như ảnh mẫu
            setIconOnly(b, d.icon, 28, d.text);
        } else {
            b->setFixedSize(52, 40);
        }
        if (QString(d.text) == "Slots")
            connect(b, &QPushButton::clicked, this, &HudCards::slotsClicked);
        else if (QString(d.text) == "Shop")
            connect(b, &QPushButton::clicked, this, &HudCards::shopClicked);
        else if (QString(d.text) == "Bag")
            connect(b, &QPushButton::clicked, this, &HudCards::bagClicked);
        else
            connect(b, &QPushButton::clicked, this, [this, msg] { emit comingSoon(msg); });
        row->addWidget(b);
    }
    c.body->addLayout(row);
    return c.frame;
}

QWidget* HudCards::buildActionRow() {
    auto* holder = new QWidget;
    auto* row = new QHBoxLayout(holder);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(14);                // khe nhỏ giữa 4 nút

    m_waterBtn = new PlateButton("Water", kWaterPlate);
    m_waterBtn->setObjectName("waterBtn");
    m_fertilizeBtn = new PlateButton("Fertilize", kFertilizePlate);
    m_fertilizeBtn->setObjectName("fertilizeBtn");
    m_harvestBtn = new PlateButton("Harvest", kHarvestPlate);
    m_harvestBtn->setObjectName("harvestBtn");

    m_shovelBtn = new PlateButton("Shovel", kShovelPlate);        // trước đây nằm ở thẻ Speed bên phải
    m_shovelBtn->setObjectName("shovelBtn");
    connect(m_shovelBtn, &QPushButton::clicked, this, &HudCards::shovelClicked);

    connect(m_waterBtn, &QPushButton::clicked, this, &HudCards::waterClicked);
    connect(m_fertilizeBtn, &QPushButton::clicked, this, &HudCards::fertilizeClicked);
    connect(m_harvestBtn, &QPushButton::clicked, this, &HudCards::harvestClicked);

    // Icon đã nằm sẵn trong ảnh của từng nút nên không gắn thêm icon riêng
    for (QPushButton* b : {m_waterBtn, m_fertilizeBtn, m_harvestBtn, m_shovelBtn}) {
        b->setFixedSize(kActionBtnW, kActionBtnH);   // cả 4 nút bằng nhau (HudScaler tự nhân theo cỡ cửa sổ)
        row->addWidget(b);
    }
    return holder;
}

QWidget* HudCards::buildMessageCard() {
    Card c = makeCard();
    c.body->setContentsMargins(0, 0, 0, 0);
    c.body->setSpacing(0);
    c.frame->setFixedWidth(kSideCardWidth);

    // Thanh tiêu đề xanh: chuông + "Notification" + nút X đỏ
    auto* header = new QFrame;
    header->setObjectName("notiHeader");
    header->setFixedHeight(32);
    auto* hl = new QHBoxLayout(header);
    hl->setContentsMargins(8, 3, 6, 3);
    hl->setSpacing(6);

    auto* bell = new QLabel;
    bell->setFixedSize(20, 20);
    bell->setPixmap(pixelPixmap("builtin:bell", 20));
    bell->setProperty("pxIconFile", "builtin:bell");
    bell->setProperty("pxIconPx", 20);
    hl->addWidget(bell);

    auto* title = new QLabel("Notification");
    title->setObjectName("notiTitle");
    hl->addWidget(title, 1);

    auto* close = new QPushButton("X");
    close->setObjectName("notiClose");
    close->setFixedSize(22, 22);
    close->setCursor(Qt::PointingHandCursor);
    close->setToolTip("Đóng thông báo");
    connect(close, &QPushButton::clicked, this, [this] { m_slide->slideOut(); });
    hl->addWidget(close);
    c.body->addWidget(header);

    // Nội dung thông báo
    auto* content = new QWidget;
    auto* cl = new QVBoxLayout(content);
    cl->setContentsMargins(12, 8, 12, 10);
    m_messageLabel = new QLabel(kDefaultTip);
    m_messageLabel->setObjectName("message");
    m_messageLabel->setWordWrap(true);
    m_messageLabel->setMinimumHeight(36);
    cl->addWidget(m_messageLabel);
    c.body->addWidget(content);
    m_slide = new SlideHost(c.frame);

    // Hết 5 giây: thẻ Notification tự trượt ra và ẩn (bấm X cũng trượt ra ngay)
    m_messageTimer.setSingleShot(true);
    connect(&m_messageTimer, &QTimer::timeout, this, [this] { m_slide->slideOut(); });
    return m_slide;
}

QWidget* HudCards::buildMenuButton() {
    auto* btn = new QPushButton("Menu");
    btn->setObjectName("iconBtn");
    btn->setFixedSize(44, 44);
    setIconOnly(btn, "icons/ui_menu.png", 30, "Menu");
    connect(btn, &QPushButton::clicked, this, &HudCards::menuClicked);
    return btn;
}

void HudCards::setCoins(long long coins) { m_coinLabel->setText(QString::number(coins)); }

void HudCards::showPlant(const pg::Plant* p, bool unlocked, int fertilizer, bool busy) {
    if (!p) {
        m_plantTitle->setText(unlocked ? "Empty slot" : "Locked slot");
        m_plantInfo->setText(unlocked ? "Click the pot to plant a seed." : "Unlock it to use it.");
        for (QProgressBar* bar : {m_waterBar, m_nutrientBar, m_healthBar, m_growthBar}) bar->setValue(0);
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

    const bool alive = p && !p->isWithered();
    m_waterBtn->setEnabled(alive && !busy);
    m_fertilizeBtn->setText(QString("Fertilize (%1)").arg(fertilizer));
    m_fertilizeBtn->setEnabled(alive && fertilizer > 0 && !busy);
    m_harvestBtn->setEnabled(p && pg::readyToHarvest(*p) && !busy);
    m_shovelBtn->setEnabled(p != nullptr && !busy);
}

void HudCards::lockWater()     { m_waterBtn->setEnabled(false); }
void HudCards::lockFertilize() { m_fertilizeBtn->setEnabled(false); }
void HudCards::lockShovel()    { m_shovelBtn->setEnabled(false); }
void HudCards::resetSpeed()    { m_speedBox->setCurrentIndex(0); }

void HudCards::notify(const QString& message) {
    m_messageLabel->setText(message);
    m_slide->refit();
    m_slide->slideIn();                    // có thông báo mới => trượt vào lại nếu người chơi đã bấm X
    m_messageTimer.start(kNotificationMs);
}

void HudCards::showDefaultTip() { notify(kDefaultTip); }

void HudCards::refitNotification() { if (m_slide) m_slide->refit(); }

} // namespace ui
