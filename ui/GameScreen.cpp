#include "GameScreen.h"
#include "PixelTheme.h"
#include "PixelWidgets.h"
#include "PlantView.h"
#include "core/Plant.h"
#include <QGridLayout>
#include <QHBoxLayout>
#include <QImage>
#include <QLabel>
#include <QPainter>
#include <QVBoxLayout>

namespace ui {
using namespace theme;

namespace {

// Nen phong vuon ve bang code o do phan giai thap 320x180 roi phong to (nearest) => chat pixel.
// Muon dung anh rieng: thay ham nay bang QImage(":/assets/ui/background.png").
QImage buildScene() {
    QImage img(320, 180, QImage::Format_ARGB32);
    QPainter p(&img);
    p.setPen(Qt::NoPen);
    p.setRenderHint(QPainter::Antialiasing, false);

    // tuong + soc
    p.fillRect(0, 0, 320, 180, QColor(0xCF, 0xE6, 0xDB));
    for (int x = 0; x < 320; x += 20) p.fillRect(x, 0, 10, 120, QColor(0xC6, 0xDF, 0xD3));
    // san go
    p.fillRect(0, 120, 320, 5, QColor(0xE9, 0xD6, 0x9C));
    p.fillRect(0, 125, 320, 55, QColor(0xF3, 0xE4, 0xB5));
    for (int y = 133; y < 180; y += 10) p.fillRect(0, y, 320, 1, QColor(0xE6, 0xD2, 0x98));

    // cua so nhin ra vuon
    p.fillRect(20, 20, 66, 74, QColor(0xFF, 0xF3, 0xC2));
    p.setClipRect(QRect(24, 24, 58, 66));
    p.fillRect(24, 24, 58, 66, QColor(0xBF, 0xE9, 0xFF));
    p.setBrush(QColor(0xFF, 0xFF, 0xFF));
    p.drawEllipse(QRect(32, 34, 22, 8));
    p.drawEllipse(QRect(44, 30, 18, 10));
    p.setBrush(QColor(0x9B, 0xE0, 0x8F));
    p.drawEllipse(QRect(18, 56, 46, 40));
    p.setBrush(QColor(0x7F, 0xD0, 0x7A));
    p.drawEllipse(QRect(46, 62, 50, 38));
    p.setBrush(Qt::NoBrush);
    p.setClipping(false);
    p.fillRect(51, 24, 4, 66, QColor(0xFF, 0xF3, 0xC2));
    p.fillRect(24, 55, 58, 4, QColor(0xFF, 0xF3, 0xC2));
    p.fillRect(16, 94, 74, 5, QColor(0xE9, 0xD6, 0x9C));
    // rem cua + diem rem
    for (int x = 10; x < 24; x += 4) p.fillRect(x, 16, 2, 84, QColor(0xEF, 0xC9, 0x4C));
    for (int x = 82; x < 96; x += 4) p.fillRect(x, 16, 2, 84, QColor(0xEF, 0xC9, 0x4C));
    p.fillRect(10, 16, 14, 84, QColor(0xF6, 0xD8, 0x6B, 150));
    p.fillRect(82, 16, 14, 84, QColor(0xF6, 0xD8, 0x6B, 150));
    p.fillRect(8, 12, 90, 6, QColor(0xF1, 0xC9, 0x4A));

    // dong ho tron tren tuong (mat troi + may)
    p.setBrush(QColor(0xF0, 0xD2, 0x7A));
    p.drawEllipse(QRect(137, 14, 48, 48));
    p.setBrush(QColor(0xFF, 0xF6, 0xD0));
    p.drawEllipse(QRect(141, 18, 40, 40));
    p.setBrush(QColor(0xF5, 0xC5, 0x18));
    p.drawEllipse(QRect(149, 24, 16, 16));
    p.setBrush(QColor(0xFF, 0xFF, 0xFF));
    p.drawEllipse(QRect(156, 38, 18, 10));

    // ke sach ben phai
    p.fillRect(246, 48, 62, 74, QColor(0xA9, 0xB8, 0xD0));
    p.fillRect(250, 52, 54, 66, QColor(0x8E, 0x9F, 0xBB));
    p.fillRect(250, 84, 54, 3, QColor(0xA9, 0xB8, 0xD0));
    const QColor books[] = {QColor(0xE8, 0x87, 0x5A), QColor(0xF5, 0xC5, 0x18), QColor(0x7F, 0xD0, 0x7A),
                            QColor(0xE8, 0x58, 0x7A), QColor(0x4D, 0xA3, 0xE8)};
    for (int i = 0; i < 5; ++i) {
        p.fillRect(253 + i * 10, 62 + (i % 2) * 3, 8, 22 - (i % 2) * 3, books[i]);
        p.fillRect(253 + i * 10, 94 + (i % 3) * 2, 8, 24 - (i % 3) * 2, books[(i + 2) % 5]);
    }

    // tham duoi cay
    p.setBrush(QColor(0xFB, 0xF4, 0xD9));
    p.drawEllipse(QRect(95, 136, 130, 34));
    p.setBrush(QColor(0xF3, 0xE6, 0xBA));
    p.drawEllipse(QRect(105, 141, 110, 24));

    // chau cay nho goc trai
    p.setBrush(QColor(0xC1, 0x6C, 0x3F));
    p.drawRect(QRect(8, 150, 18, 14));
    p.setBrush(QColor(0x5F, 0xB8, 0x6A));
    p.drawEllipse(QRect(4, 128, 14, 26));
    p.drawEllipse(QRect(14, 124, 14, 30));
    p.end();
    return img;
}

QLabel* makeLabel(const QString& text, int px, const QColor& color, bool bold = true) {
    auto* l = new QLabel(text);
    l->setFont(theme::font(px, bold));
    l->setStyleSheet(QStringLiteral("color:%1;background:transparent;").arg(color.name()));
    return l;
}

// O nho gom icon + 2 dong chu (thoi gian, xu)
PixelPanel* makeChip(const QString& iconName, QLabel* line1, QLabel* line2) {
    auto* chip = new PixelPanel;
    auto* row = new QHBoxLayout;
    row->setSpacing(10);
    auto* ic = new QLabel;
    ic->setPixmap(theme::icon(iconName, 3));
    ic->setStyleSheet(QStringLiteral("background:transparent;"));
    auto* col = new QVBoxLayout;
    col->setSpacing(0);
    col->addWidget(line1);
    col->addWidget(line2);
    row->addWidget(ic);
    row->addLayout(col, 1);
    chip->body()->addLayout(row);
    return chip;
}

} // namespace

GameScreen::GameScreen(QWidget* parent) : QWidget(parent) {
    buildHud();
}

void GameScreen::buildHud() {
    auto* grid = new QGridLayout(this);
    grid->setContentsMargins(20, 20, 20, 20);
    grid->setHorizontalSpacing(16);
    grid->setVerticalSpacing(12);
    grid->setColumnMinimumWidth(0, 250);
    grid->setColumnMinimumWidth(2, 300);
    grid->setColumnStretch(1, 1);
    grid->setRowStretch(1, 1);

    // ---------- Cot trai: nguoi choi, gio, xu, toc do ----------
    auto* left = new QWidget;
    auto* leftCol = new QVBoxLayout(left);
    leftCol->setContentsMargins(0, 0, 0, 0);
    leftCol->setSpacing(10);

    auto* player = new PixelPanel;
    {
        auto* row = new QHBoxLayout;
        row->setSpacing(12);
        auto* avatar = new QLabel;
        avatar->setPixmap(theme::icon(QStringLiteral("sprout"), 4));
        avatar->setAlignment(Qt::AlignCenter);
        avatar->setFixedSize(60, 60);
        avatar->setStyleSheet(QStringLiteral("background:#7FD1B0;border:3px solid #1F6F55;"));
        m_levelLabel = makeLabel(QStringLiteral("Lv. 1"), 16, kText);
        m_nameLabel  = makeLabel(QStringLiteral("Player"), 14, kText.lighter(130));
        m_xpLabel    = makeLabel(QStringLiteral("XP 0 / 35"), 12, kText.lighter(130), false);
        auto* col = new QVBoxLayout;
        col->setSpacing(2);
        col->addWidget(m_levelLabel);
        col->addWidget(m_nameLabel);
        col->addWidget(m_xpLabel);
        row->addWidget(avatar);
        row->addLayout(col, 1);
        player->body()->addLayout(row);
    }
    leftCol->addWidget(player);

    m_timeTitle = makeLabel(QStringLiteral("Day"), 14, kText);
    m_timeValue = makeLabel(QStringLiteral("--:--"), 12, kText.lighter(130));
    leftCol->addWidget(makeChip(QStringLiteral("sun"), m_timeTitle, m_timeValue));

    auto* coinTitle = makeLabel(QStringLiteral("Coins"), 14, kText);
    m_coinValue = makeLabel(QStringLiteral("0"), 16, kText);
    leftCol->addWidget(makeChip(QStringLiteral("coin"), coinTitle, m_coinValue));

    m_speedBtn = new PixelButton(QStringLiteral("Speed x1"), PixelButton::Style::Secondary);
    m_speedBtn->setToolTip(QStringLiteral("Fast-forward time for demos (x1 / x10 / x60)"));
    leftCol->addWidget(m_speedBtn);
    leftCol->addStretch(1);
    grid->addWidget(left, 0, 0, 2, 1, Qt::AlignTop);

    // ---------- Giua tren: Health ----------
    m_health = new StatBar(QStringLiteral("Health"), QStringLiteral("heart"), kBarHealth);
    m_health->setFixedWidth(380);
    grid->addWidget(m_health, 0, 1, Qt::AlignHCenter | Qt::AlignTop);

    // ---------- Cot phai: Water + Nutrient, menu Garden ----------
    auto* right = new QWidget;
    auto* rightCol = new QVBoxLayout(right);
    rightCol->setContentsMargins(0, 0, 0, 0);
    rightCol->setSpacing(12);

    auto* stats = new PixelPanel;
    stats->body()->setSpacing(0);
    m_water    = new StatBar(QStringLiteral("Water"),    QStringLiteral("drop"), kBarWater,    false);
    m_nutrient = new StatBar(QStringLiteral("Nutrient"), QStringLiteral("leaf"), kBarNutrient, false);
    stats->body()->addWidget(m_water);
    stats->body()->addWidget(m_nutrient);
    rightCol->addWidget(stats);

    auto* menu = new PixelPanel;
    menu->setHeader(QStringLiteral("Garden"), kHeaderGreen, QStringLiteral("sprout"));
    menu->body()->setSpacing(2);
    m_harvestBtn = new PixelButton(QStringLiteral("Harvest"), PixelButton::Style::Row);
    m_harvestBtn->setIconName(QStringLiteral("coin"));
    m_plantBtn = new PixelButton(QStringLiteral("Plant seed"), PixelButton::Style::Row);
    m_plantBtn->setIconName(QStringLiteral("sprout"));
    menu->body()->addWidget(m_harvestBtn);
    menu->body()->addWidget(m_plantBtn);
    rightCol->addWidget(menu);
    rightCol->addStretch(1);
    right->setFixedWidth(300);
    grid->addWidget(right, 0, 2, 2, 1, Qt::AlignTop);

    // ---------- Giua: cay ----------
    m_plantView = new PlantView;
    grid->addWidget(m_plantView, 1, 1);

    // ---------- Duoi trai: Shop / Bag / Decorate / Settings ----------
    auto* tools = new QWidget;
    auto* toolsRow = new QHBoxLayout(tools);
    toolsRow->setContentsMargins(0, 0, 0, 0);
    toolsRow->setSpacing(8);
    struct ToolDef { const char* icon; const char* tip; void (GameScreen::*sig)(); };
    const ToolDef tools4[] = {
        {"shop",  "Shop",     &GameScreen::shopClicked},
        {"bag",   "Bag",      &GameScreen::bagClicked},
        {"brush", "Decorate", &GameScreen::decorateClicked},
        {"gear",  "Settings", &GameScreen::settingsClicked},
    };
    for (const ToolDef& d : tools4) {
        auto* b = new PixelButton(PixelButton::Style::Icon);
        b->setIconName(QString::fromLatin1(d.icon));
        b->setToolTip(QString::fromLatin1(d.tip));
        connect(b, &QAbstractButton::clicked, this, d.sig);
        toolsRow->addWidget(b);
    }
    toolsRow->addStretch(1);
    grid->addWidget(tools, 2, 0, Qt::AlignLeft | Qt::AlignBottom);

    // ---------- Duoi giua: the Water / Fertilize ----------
    auto* actions = new QWidget;
    auto* actionsRow = new QHBoxLayout(actions);
    actionsRow->setContentsMargins(0, 0, 0, 0);
    actionsRow->setSpacing(14);
    m_waterBtn = new PixelButton(QStringLiteral("Water"), PixelButton::Style::Card);
    m_waterBtn->setIconName(QStringLiteral("can"));
    m_waterBtn->setHeaderColor(kHeaderBlue);
    m_waterBtn->setFixedSize(140, 140);
    m_fertBtn = new PixelButton(QStringLiteral("Fertilize"), PixelButton::Style::Card);
    m_fertBtn->setIconName(QStringLiteral("sack"));
    m_fertBtn->setHeaderColor(kHeaderOrange);
    m_fertBtn->setFixedSize(140, 140);
    actionsRow->addWidget(m_waterBtn);
    actionsRow->addWidget(m_fertBtn);
    grid->addWidget(actions, 2, 1, Qt::AlignHCenter | Qt::AlignBottom);

    // ---------- Duoi phai: goi y ----------
    auto* tip = new PixelPanel;
    {
        auto* row = new QHBoxLayout;
        row->setSpacing(10);
        auto* ic = new QLabel;
        ic->setPixmap(theme::icon(QStringLiteral("sprout"), 3));
        ic->setStyleSheet(QStringLiteral("background:transparent;"));
        m_tipLabel = makeLabel(QStringLiteral("Take care of your plant!"), 13, kText);
        m_tipLabel->setWordWrap(true);
        m_tipLabel->setMinimumHeight(44);
        row->addWidget(ic);
        row->addWidget(m_tipLabel, 1);
        tip->body()->addLayout(row);
    }
    tip->setFixedWidth(300);
    grid->addWidget(tip, 2, 2, Qt::AlignRight | Qt::AlignBottom);

    // ---------- Noi tin hieu ----------
    connect(m_waterBtn,   &QAbstractButton::clicked, this, &GameScreen::waterClicked);
    connect(m_fertBtn,    &QAbstractButton::clicked, this, &GameScreen::fertilizeClicked);
    connect(m_harvestBtn, &QAbstractButton::clicked, this, &GameScreen::harvestClicked);
    connect(m_plantBtn,   &QAbstractButton::clicked, this, &GameScreen::plantSeedClicked);
    connect(m_speedBtn,   &QAbstractButton::clicked, this, &GameScreen::speedClicked);
    connect(m_plantView,  &PlantView::plantClicked,  this, [this] {
        if (m_harvestBtn->isEnabled()) emit harvestClicked();      // bam vao cay chin = thu hoach
    });

    updateFromPlant(nullptr);
}

// ============================ Cap nhat hien thi ============================

void GameScreen::setPlayer(const QString& name, int level, int xp, int xpNext) {
    m_nameLabel->setText(name);
    m_levelLabel->setText(QStringLiteral("Lv. %1").arg(level));
    m_xpLabel->setText(QStringLiteral("XP %1 / %2").arg(xp).arg(xpNext));
}

void GameScreen::setCoins(int coins) { m_coinValue->setText(QString::number(coins)); }

void GameScreen::setClock(const QString& hhmm, bool daytime) {
    m_timeTitle->setText(daytime ? QStringLiteral("Day") : QStringLiteral("Night"));
    m_timeValue->setText(hhmm);
}

void GameScreen::setSpeed(int multiplier) {
    m_speedBtn->setText(QStringLiteral("Speed x%1").arg(multiplier));
}

void GameScreen::setTip(const QString& text) { m_tipLabel->setText(text); }

void GameScreen::updateFromPlant(const pg::Plant* plant) {
    m_plantView->setPlant(plant);

    const bool has = plant != nullptr;
    const bool alive = has && !plant->isWithered();
    m_health->setValue(has ? plant->health() : 0);
    m_water->setValue(has ? plant->water() : 0);
    m_nutrient->setValue(has ? plant->nutrient() : 0);

    bool canHarvest = false;
    if (alive && plant->isMature()) {
        const auto* fruit = dynamic_cast<const pg::FruitTree*>(plant);
        canHarvest = fruit ? fruit->hasFruit() : true;
    }
    m_waterBtn->setEnabled(alive);
    m_fertBtn->setEnabled(alive);
    m_harvestBtn->setEnabled(canHarvest);
    m_plantBtn->setEnabled(!has || plant->isWithered());

    if (!has)                       setTip(QStringLiteral("The pot is empty. Plant a seed to start!"));
    else if (plant->isWithered())   setTip(QStringLiteral("Your plant has withered. Clear the pot and try again."));
    else if (!plant->pests().empty()) setTip(QStringLiteral("Pests! Tap the bugs to remove them."));
    else if (canHarvest)            setTip(QStringLiteral("Ready to harvest!"));
    else if (plant->water() < pg::cfg::kLowWater) setTip(QStringLiteral("Water is low! Give it a drink."));
    else if (plant->nutrient() < pg::cfg::kLowNutrient) setTip(QStringLiteral("It needs some fertilizer."));
    else                            setTip(QStringLiteral("Take care of your plant!"));
}

// ============================ Ve nen ============================

void GameScreen::resizeEvent(QResizeEvent* e) {
    QWidget::resizeEvent(e);
    m_bgScaled = QPixmap();   // ve lai nen theo kich thuoc moi
}

void GameScreen::paintEvent(QPaintEvent*) {
    if (m_bgScaled.size() != size()) {
        static const QImage scene = buildScene();
        // Phong to phu kin cua so (cat bot phan thua), nearest de giu pixel
        const QImage scaled = scene.scaled(size(), Qt::KeepAspectRatioByExpanding, Qt::FastTransformation);
        m_bgScaled = QPixmap::fromImage(scaled.copy((scaled.width() - width()) / 2,
                                                    (scaled.height() - height()) / 2,
                                                    width(), height()));
    }
    QPainter p(this);
    p.drawPixmap(0, 0, m_bgScaled);
}

} // namespace ui
