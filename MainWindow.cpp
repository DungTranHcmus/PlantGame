#include "MainWindow.h"
#include <QCloseEvent>
#include <QComboBox>
#include <QCursor>
#include <QDir>
#include <QFile>
#include <QFrame>
#include <QKeyEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QPixmap>
#include <QProgressBar>
#include <QPushButton>
#include <QSettings>
#include <QStackedLayout>
#include <QStandardPaths>
#include <QVBoxLayout>
#include <cmath>
#include "core/GameManager.h"
#include "core/PlantFactory.h"
#include "core/PlantQuery.h"
#include "core/SaveManager.h"
#include "ui/AuthOverlay.h"
#include "ui/BackgroundThemes.h"
#include "ui/BagOverlay.h"
#include <algorithm>
#include "ui/GameView.h"
#include "ui/PauseOverlay.h"
#include "ui/BugHuntOverlay.h"
#include <QAudio>
#include "ui/PotSkins.h"
#include "ui/ShopOverlay.h"
#include "ui/SlotSelectScreen.h"
#include "ui/TransitionOverlay.h"

namespace {

constexpr const char* kFertilizerId = "fertilizer";
constexpr int         kStartFertilizer = 3;   // tạm: khi chưa có Shop thì tặng sẵn vài bao phân
constexpr const char* kDefaultTip = "Take care of your plants!";
constexpr int         kSideCardWidth = 240;   // chiều rộng thẻ ở cột trái/phải

// Thư mục dữ liệu người dùng: <AppData>/PlantGame/accounts và /saves
QString dataDir(const char* sub) {
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/" + sub;
    QDir().mkpath(dir);
    return dir;
}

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

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), m_authManager(m_hasher, dataDir("accounts").toStdString()) {
    setWindowTitle("Plant Game");
    resize(1024, 640);
    setMinimumSize(900, 600);

    // Nhạc nền: phát lần lượt 3 bài rồi quay lại bài đầu
    m_playlist = {
        "qrc:/assets/music/bgm1.mp3",
        "qrc:/assets/music/bgm2.mp3",
        "qrc:/assets/music/bgm3.mp3",
    };
    m_audio = new QAudioOutput(this);
    m_audio->setVolume(0.4);                       // sẽ được đồng bộ với thanh Music của màn Pause bên dưới
    m_music = new QMediaPlayer(this);
    m_music->setAudioOutput(m_audio);
    connect(m_music, &QMediaPlayer::mediaStatusChanged, this,
            [this](QMediaPlayer::MediaStatus st) {
        if (st == QMediaPlayer::EndOfMedia) {      // hết bài -> qua bài kế
            m_track = (m_track + 1) % m_playlist.size();
            m_music->setSource(QUrl(m_playlist[m_track]));
            m_music->play();
        }
    });
    m_music->setSource(QUrl(m_playlist[m_track]));
    m_music->play();

    // Màn chơi (ảnh 2): lưới 3x3, góc là thẻ HUD, giữa để trống cho cây trong chậu (GameView tự vẽ)
    m_view = new GameView(QStringLiteral(":/assets/ui/bg_play.png"));
    m_view->enablePot(QPointF(0.5, 398.0 / 768.0), 288.0 / 1376.0);   // toạ độ chậu trên ảnh 1376x768
    m_view->setCleanBackground(QStringLiteral(":/assets/ui/bg_play_nopot.png"));   // nền không chậu, để vẽ skin
    auto* central = m_view;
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

    root->addWidget(buildIconBar(), 2, 0, Qt::AlignBottom | Qt::AlignLeft);
    root->addWidget(buildActionRow(), 2, 1, Qt::AlignBottom | Qt::AlignHCenter);
    root->addWidget(buildMessageCard(), 2, 2, Qt::AlignBottom | Qt::AlignRight);

    // Cảnh 1 - đăng nhập: ảnh nền 1 + lớp Welcome phủ lên (StackAll: widget "current" nằm trên cùng)
    auto* loginScene = new QWidget;
    auto* loginLayout = new QStackedLayout(loginScene);
    loginLayout->setStackingMode(QStackedLayout::StackAll);
    m_auth = new ui::AuthOverlay;
    m_loginView = new GameView;                    // mặc định = assets/ui/background.png
    loginLayout->addWidget(m_loginView);
    {   // chưa đăng nhập thì chưa biết người chơi: dùng bộ nền được trang bị lần chơi gần nhất
        const QString last = QSettings("PlantGame", "PlantGame").value("ui/background").toString();
        m_loginView->setBackground(ui::themeFor(last.toStdString()).login);
    }
    loginLayout->addWidget(m_auth);
    loginLayout->setCurrentWidget(m_auth);
    connect(m_auth, &ui::AuthOverlay::loginSubmitted,  this, &MainWindow::onLogin);
    connect(m_auth, &ui::AuthOverlay::signupSubmitted, this, &MainWindow::onSignup);

    // Cảnh 2 - chọn slot: 5 chậu trên kệ (ảnh 3)
    m_slotScreen = new ui::SlotSelectScreen(&m_player.garden());
    connect(m_slotScreen, &ui::SlotSelectScreen::slotClicked,      this, &MainWindow::onSlotClicked);
    connect(m_slotScreen, &ui::SlotSelectScreen::logoutRequested,  this, &MainWindow::logout);

    // Cảnh 3 - màn chơi: HUD + Shop + Bag chồng lên nhau (Shop/Bag ẩn cho đến khi bấm nút)
    auto* playScene = new QWidget;
    m_playStack = new QStackedLayout(playScene);
    m_playStack->setStackingMode(QStackedLayout::StackAll);
    m_playStack->addWidget(central);                // index 0
    m_shop = new ui::ShopOverlay(m_player, pg::GameManager::instance().shop());
    m_playStack->addWidget(m_shop);
    m_shop->hide();
    m_bag = new ui::BagOverlay(m_player, pg::GameManager::instance().shop());
    m_playStack->addWidget(m_bag);
    m_bag->hide();
    m_pause = new ui::PauseOverlay;
    m_playStack->addWidget(m_pause);
    m_pause->hide();
    m_hunt = new ui::BugHuntOverlay(m_player);
    m_playStack->addWidget(m_hunt);
    m_hunt->hide();
    m_playStack->setCurrentIndex(0);

    // Bấm sâu / chậu trống / cây chín ngay trên ảnh
    connect(m_view, &GameView::pestClicked, this, [this](int i) { onPestClicked(m_selected, i); });
    connect(m_view, &GameView::emptyPotClicked, this, [this] {
        if (m_selected < m_player.garden().unlockedCount()) plantSeedInto(m_selected);
    });
    connect(m_view, &GameView::plantClicked, this, [this] {
        const pg::Plant* p = selectedPlant();
        if (p && pg::readyToHarvest(*p)) doHarvest();
    });

    // Mỗi lúc chỉ hiện 1 cảnh (StackOne); màn đen chuyển cảnh nằm trên cùng
    auto* stage = new QWidget;
    m_stack = new QStackedLayout(stage);
    m_stack->addWidget(loginScene);     // kSceneLogin
    m_stack->addWidget(m_slotScreen);   // kSceneSlots
    m_stack->addWidget(playScene);      // kScenePlay
    m_stack->setCurrentIndex(kSceneLogin);
    m_transition = new ui::TransitionOverlay(stage);
    setCentralWidget(stage);

    connect(m_pause, &ui::PauseOverlay::resumeRequested, this, &MainWindow::closePause);
    connect(m_pause, &ui::PauseOverlay::logoutRequested, this, [this] { closePause(); logout(); });
    connect(m_pause, &ui::PauseOverlay::exitRequested,   this, &MainWindow::exitGame);
    connect(m_pause, &ui::PauseOverlay::fullscreenToggled, this, [this](bool on) {
        if (on) showFullScreen(); else showNormal();
    });
    // Thanh Music (0..100) -> âm lượng nhạc nền. Đổi theo thang log cho cảm giác to/nhỏ đều tay.
    auto setMusicVolume = [this](int percent) {
        m_audio->setVolume(QAudio::convertVolume(percent / 100.0f,
                                                 QAudio::LogarithmicVolumeScale,
                                                 QAudio::LinearVolumeScale));
    };
    setMusicVolume(m_pause->musicVolume());          // đồng bộ giá trị ban đầu của thanh trượt
    connect(m_pause, &ui::PauseOverlay::musicVolumeChanged, this, setMusicVolume);
    // Thanh Sound: chưa có hiệu ứng âm thanh nào nên chưa nối; khi có thì nối vào soundVolumeChanged.
    // connect(m_pause, &ui::PauseOverlay::soundVolumeChanged, ...);

    connect(m_shop, &ui::ShopOverlay::closeRequested, this, &MainWindow::closeShop);
    connect(m_shop, &ui::ShopOverlay::purchased,      this, &MainWindow::refresh);
    connect(m_shop, &ui::ShopOverlay::equipPotRequested,        this, &MainWindow::equipPot);
    connect(m_shop, &ui::ShopOverlay::equipBackgroundRequested, this, &MainWindow::equipBackground);

    connect(m_hunt, &ui::BugHuntOverlay::closeRequested,  this, &MainWindow::closeHunt);
    connect(m_hunt, &ui::BugHuntOverlay::rewardCollected, this, &MainWindow::onHuntReward);

    connect(m_bag, &ui::BagOverlay::closeRequested,             this, &MainWindow::closeBag);
    connect(m_bag, &ui::BagOverlay::equipPotRequested,          this, &MainWindow::equipPot);
    connect(m_bag, &ui::BagOverlay::equipBackgroundRequested,   this, &MainWindow::equipBackground);
    connect(m_bag, &ui::BagOverlay::plantSeedRequested,         this, &MainWindow::plantFromBag);
    connect(m_bag, &ui::BagOverlay::useFertilizerRequested,     this, [this] {
        closeBag();                                  // đóng Bag để thấy hoạt ảnh bón phân trên màn chơi
        doFertilize();
    });

    setStyleSheet(R"(
        GameView QLabel { font-size: 14px; color: #2e5d46; }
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

    m_huntBtn = new QPushButton("Bug Hunt");
    connect(m_huntBtn, &QPushButton::clicked, this, &MainWindow::openHunt);
    c.body->addWidget(m_huntBtn);
    return c.frame;
}

QWidget* MainWindow::buildIconBar() {
    Card c = makeCard();
    auto* row = new QHBoxLayout;
    row->setSpacing(8);

    struct IconDef { const char* text; const char* message; };
    const IconDef defs[] = {
        {"Slots", ""},                         // quay lại màn chọn chậu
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
        if (QString(d.text) == "Menu")
            connect(b, &QPushButton::clicked, this, &MainWindow::openPause);
        else if (QString(d.text) == "Slots")
            connect(b, &QPushButton::clicked, this, &MainWindow::goToSlotSelect);
        else if (QString(d.text) == "Shop")
            connect(b, &QPushButton::clicked, this, &MainWindow::openShop);
        else if (QString(d.text) == "Bag")
            connect(b, &QPushButton::clicked, this, &MainWindow::openBag);
        else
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
    connect(m_view, &GameView::waterPoured, this, [this] {          // nước bắt đầu rơi: tưới thật (core cộng nước + XP)
        m_player.waterSlot(m_waterSlot);
        const auto rewards = m_player.takeRewards();
        if (!rewards.empty()) announce("Watered!", rewards);
        refresh();
    });
    connect(m_view, &GameView::wateringFinished, this, &MainWindow::refresh);   // mở khoá các nút
    connect(m_view, &GameView::fertilizerLanded, this, [this] {      // hạt chạm đất: bón phân thật (core trừ phân + bón)
        if (m_player.useFertilizer(m_fertSlot)) {
            const pg::Plant* p = m_player.garden().slot(m_fertSlot).plant();
            announce(p && p->isWithered() ? "The plant died from over-fertilizing..."
                                          : "Fertilized: +25% nutrient, growth sped up.");
        }
        refresh();
    });
    connect(m_view, &GameView::fertilizingFinished, this, &MainWindow::refresh);   // mở khoá các nút
    connect(m_fertilizeBtn, &QPushButton::clicked, this, &MainWindow::doFertilize);
    connect(m_harvestBtn, &QPushButton::clicked, this, &MainWindow::doHarvest);

    for (QPushButton* b : {m_waterBtn, m_fertilizeBtn, m_harvestBtn}) {
        b->setFixedSize(124, 56);       // thấp hơn một chút để không che đáy chậu trên ảnh nền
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

// ============================ Tài khoản / phiên chơi ============================

QString MainWindow::savePath(const QString& userKey) const {
    return dataDir("saves") + "/" + userKey + ".txt";
}

void MainWindow::onSignup(const QString& user, const QString& pass, const QString& starterId) {
    const QString key = user.trimmed().toLower();   // không phân biệt hoa thường (Windows cũng vậy)
    switch (m_authManager.registerUser(key.toStdString(), pass.toStdString())) {
        case pg::AuthResult::Ok: break;
        case pg::AuthResult::UsernameTaken:
            m_auth->showError("Username already taken.");
            return;
        default:
            m_auth->showError("Username: 3-20 letters, digits or _.\nPassword: at least 6 characters.");
            return;
    }

    // Ván mới: 1 slot, cây khởi đầu người chơi đã chọn, vài bao phân (tạm, đến khi có Shop)
    m_player = pg::Player(user.trimmed().toStdString());
    std::unique_ptr<pg::Plant> starter = pg::PlantFactory::create(starterId.toStdString());
    if (!starter) starter = pg::PlantFactory::create(pg::starterCropId());
    m_player.garden().slot(0).plantSeed(std::move(starter));
    m_player.inventory().add(kFertilizerId, kStartFertilizer);

    m_userKey = key;
    m_inGame = true;                                // để saveProgress() chịu ghi file
    if (!saveProgress()) {
        m_inGame = false;
        m_auth->showError("Could not create the save file.");
        return;
    }
    enterGame(key);
}

void MainWindow::onLogin(const QString& user, const QString& pass) {
    const QString key = user.trimmed().toLower();
    switch (m_authManager.login(key.toStdString(), pass.toStdString())) {
        case pg::AuthResult::Ok: break;
        case pg::AuthResult::UserNotFound:
            m_auth->showError("Account not found.");
            return;
        case pg::AuthResult::WrongPassword:
            m_auth->showError("Wrong password.");
            return;
        default:
            m_auth->showError("Invalid username or password.");
            return;
    }

    // Đọc vào đối tượng tạm: nếu file hỏng thì không làm hỏng trạng thái hiện tại
    pg::Player loaded(user.trimmed().toStdString());
    const QString path = savePath(key);
    if (QFile::exists(path)) {
        if (!pg::SaveManager::load(loaded, path.toStdString())) {
            m_auth->showError("Could not read the save file.");
            return;
        }
    } else {
        // Có tài khoản nhưng chưa có file lưu: bắt đầu ván mới
        loaded.garden().slot(0).plantSeed(pg::PlantFactory::create(pg::starterCropId()));
        loaded.inventory().add(kFertilizerId, kStartFertilizer);
    }
    m_player = std::move(loaded);
    enterGame(key);
}

void MainWindow::enterGame(const QString& userKey) {
    m_userKey = userKey;
    m_inGame = true;
    m_autosaveTicks = 0;
    m_clock = pg::Clock();                          // đặt lại mốc tick và tốc độ x1
    m_speedBox->setCurrentIndex(0);

    // Offline (chậm 50%, tối đa 8 giờ) rồi sự kiện sâu: do GameManager (core) tính
    pg::GameManager::instance().startSession(m_player, pg::Clock::nowSeconds());

    int pests = 0;
    for (int i = 0; i < m_player.garden().unlockedCount(); ++i)
        if (const pg::Plant* p = m_player.garden().slot(i).plant()) pests += static_cast<int>(p->pests().size());

    selectSlot(0);
    applyBackground();
    announce(pests > 0 ? "Pests attacked while you were away! Tap them to remove."
                       : "Welcome! Water your plants and harvest when they are ready.");

    // Màn đen quét trái -> phải, rồi sang cảnh chọn slot (ảnh 3)
    m_transition->play([this] {
        m_auth->hide();
        m_playStack->setCurrentIndex(0);
        m_stack->setCurrentIndex(kSceneSlots);
        m_slotScreen->update();
    });
}

void MainWindow::logout() {
    if (m_transition->isRunning()) return;
    m_hunt->abort();                                // dang choi Bat sau / chua bam Collect: nhan thuong truoc khi luu
    pg::GameManager::instance().endSession(pg::Clock::nowSeconds());
    saveProgress();
    m_inGame = false;                               // dừng tick + autosave ngay
    m_userKey.clear();

    // Màn đen che kín rồi mới dọn dữ liệu và quay về cảnh đăng nhập
    m_transition->play([this] {
        m_player = pg::Player("Guest");
        m_shop->hide();
        m_bag->hide();
        m_pause->hide();
        m_hunt->hide();
        m_paused = false;
        m_playStack->setCurrentIndex(0);
        selectSlot(0);
        applyBackground();
        m_auth->reset();
        m_auth->show();
        m_stack->setCurrentIndex(kSceneLogin);
    });
}

void MainWindow::openShop() {
    if (!m_inGame) return;
    m_shop->open(m_selected);
    m_shop->show();
    m_playStack->setCurrentWidget(m_shop);          // nam tren man hinh choi (StackAll)
    m_shop->setFocus();                             // de phim Esc dong duoc Shop
}

void MainWindow::closeShop() {
    m_shop->hide();
    m_playStack->setCurrentIndex(0);
    refresh();
}

void MainWindow::openBag() {
    if (!m_inGame) return;
    m_bag->open(m_selected);
    m_bag->show();
    m_playStack->setCurrentWidget(m_bag);
    m_bag->setFocus();
}

void MainWindow::closeBag() {
    m_bag->hide();
    m_playStack->setCurrentIndex(0);
    refresh();
}

void MainWindow::openHunt() {
    if (!m_inGame) return;
    m_hunt->open();                                 // ve man Intro + cap nhat dong ho cho
    m_hunt->show();
    m_playStack->setCurrentWidget(m_hunt);          // nam tren man choi (StackAll)
    m_hunt->setFocus();                             // de phim Esc hoat dong
}

void MainWindow::closeHunt() {
    m_hunt->hide();
    m_playStack->setCurrentIndex(0);
    refresh();
}

void MainWindow::onHuntReward(const pg::HuntResult& r) {
    m_player.claimHunt(r, pg::Clock::nowSeconds());
    announce(QString("Bug Hunt: %1 bugs caught! +%2 coins, +%3 XP").arg(r.caught).arg(r.coins).arg(r.xp),
             m_player.takeRewards());               // dung takeRewards() nhu cac hanh dong khac (level up neu co)
    saveProgress();                                 // luu ngay de cooldown khong bi mat neu tat dot ngot
    refresh();
}

void MainWindow::equipPot(const QString& potId) {
    if (m_player.equipPot(m_selected, potId.toStdString())) announce("Pot changed.");
    else announce("Could not change the pot of this slot.");
    refresh();
}

void MainWindow::equipBackground(const QString& bgId) {
    if (m_player.equipBackground(bgId.toStdString())) { applyBackground(); announce("Background changed."); }
    else announce("You do not own that background.");
}

void MainWindow::plantFromBag(const QString& speciesId) {
    const std::string id = speciesId.toStdString();
    if (!m_player.plantSeed(m_selected, id)) { announce("Select an empty slot first."); return; }
    const pg::SpeciesInfo* sp = pg::PlantFactory::find(id);
    announce(QString("Planted %1.").arg(sp ? QString::fromStdString(sp->displayName) : QString()));
    refresh();
}

void MainWindow::applyPotSkin() {
    if (!m_view) return;
    std::string asset = ui::kDefaultPotAsset;                       // pot_default = Basic pot
    const int slot = std::clamp(m_selected, 0, pg::cfg::kMaxSlots - 1);
    const std::string& id = m_player.garden().slot(slot).potSkinId();
    const pg::Item* it = pg::GameManager::instance().shop().find(id);
    if (it && it->type() == pg::ItemType::PotSkin)
        asset = static_cast<const pg::PotSkin*>(it)->assetPath();
    m_view->setPotSkin(QString(":/") + QString::fromStdString(asset), ui::potRimRow(asset));
}

void MainWindow::applyBackground() {
    const std::string& id = m_player.backgroundId();
    const pg::Item* it = pg::GameManager::instance().shop().find(id);
    const bool owned = it && it->type() == pg::ItemType::Background;
    applyTheme(owned ? id : std::string());
}

void MainWindow::applyTheme(const std::string& bgId) {
    const ui::BackgroundTheme& t = ui::themeFor(bgId);
    m_slotScreen->setTheme(t);
    m_view->setBackground(t.play);          // rỗng = ảnh mặc định
    m_view->setHanging(t.rope);             // có dây => chậu treo từ trần
    if (m_inGame) {                          // lúc đăng xuất (m_inGame = false) giữ nguyên nền login
        m_loginView->setBackground(t.login);
        QSettings("PlantGame", "PlantGame").setValue("ui/background", QString::fromStdString(bgId));
    }
}

void MainWindow::openPause() {
    if (!m_inGame || m_paused) return;
    m_paused = true;                                // onTick bỏ qua thời gian trôi trong lúc Pause
    m_pause->open(isFullScreen());
    m_pause->show();
    m_playStack->setCurrentWidget(m_pause);         // nằm trên màn chơi (StackAll)
    m_pause->setFocus();                            // để Esc tiếp tục được game
}

void MainWindow::closePause() {
    m_pause->hide();
    m_playStack->setCurrentIndex(0);
    m_paused = false;
    refresh();
}

void MainWindow::exitGame() {
    const auto ans = QMessageBox::question(this, "Exit",
        "Exit the game?\nYour progress will be saved.",
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (ans == QMessageBox::Yes) close();           // closeEvent lưu tiến trình rồi thoát
}

void MainWindow::keyPressEvent(QKeyEvent* e) {
    // Esc khi đang chơi (không có Shop/Bag/Pause che, không đang chuyển cảnh) = mở Pause
    if (e->key() == Qt::Key_Escape && m_inGame && !m_transition->isRunning() &&
        m_stack->currentIndex() == kScenePlay && m_playStack->currentIndex() == 0) {
        openPause();
        return;
    }
    QMainWindow::keyPressEvent(e);
}

bool MainWindow::saveProgress() {
    if (!m_inGame) return false;
    m_player.setLastLogout(pg::Clock::nowSeconds());   // mốc để tính offline lần sau (kể cả khi bị tắt đột ngột)
    const bool ok = pg::SaveManager::save(m_player, savePath(m_userKey).toStdString());
    if (!ok) announce("Could not save your progress!");
    return ok;
}

void MainWindow::closeEvent(QCloseEvent* e) {
    if (m_inGame) {
        m_hunt->abort();                            // thoat khi dang choi Bat sau: van nhan thuong da bat
        pg::GameManager::instance().endSession(pg::Clock::nowSeconds());
        saveProgress();
    }
    e->accept();
}

// ============================ Vòng lặp & hiển thị ============================

void MainWindow::onTick() {
    if (!m_inGame) return;                           // chưa đăng nhập: game tạm dừng
    if (m_paused) { m_clock.tick(); return; }        // Pause: bỏ phần thời gian trôi qua để không bị "nhảy" khi tiếp tục
    m_player.garden().advanceAll(m_clock.tick());   // online: rate 1.0, offline = false
    if (++m_autosaveTicks >= 30) {                  // tự lưu mỗi 30 giây
        m_autosaveTicks = 0;
        saveProgress();
    }
    refresh();
}

pg::Plant* MainWindow::selectedPlant() const {
    if (m_selected >= m_player.garden().unlockedCount()) return nullptr;
    return m_player.garden().slot(m_selected).plant();
}

void MainWindow::selectSlot(int index) {
    m_selected = index;
    refresh();
}

void MainWindow::refresh() {
    // --- thẻ hồ sơ ---
    m_nameLabel->setText(QString::fromStdString(m_player.username()));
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

    applyPotSkin();                                            // chậu theo skin đang trang bị
    if (m_view)       m_view->setPlant(selectedPlant());       // vẽ cây trong chậu
    if (m_slotScreen) m_slotScreen->update();                  // nhãn Ready!/Withered trên kệ

    // --- bảng chỉ số + nút ---
    const pg::Plant* p = selectedPlant();
    const bool alive = p && !p->isWithered();

    if (!p) {
        const bool unlocked = m_selected < m_player.garden().unlockedCount();
        m_plantTitle->setText(unlocked ? "Empty slot" : "Locked slot");
        m_plantInfo->setText(unlocked ? "Click the pot to plant a seed." : "Unlock it to use it.");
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
    const bool watering = m_view && (m_view->isWatering() || m_view->isFertilizing());   // đang chạy hoạt ảnh tưới / bón
    m_waterBtn->setEnabled(alive && !watering);
    m_fertilizeBtn->setText(QString("Fertilize (%1)").arg(fertilizer));
    m_fertilizeBtn->setEnabled(alive && fertilizer > 0 && !watering);
    m_harvestBtn->setEnabled(p && pg::readyToHarvest(*p) && !watering);
    m_shovelBtn->setEnabled(p != nullptr);
}

// ============================ Tương tác ============================

void MainWindow::onSlotClicked(int index) {
    const int unlocked = m_player.garden().unlockedCount();
    if (index < unlocked)       goToPlay(index);        // chậu đã mở: màn đen -> màn chơi
    else if (index == unlocked) unlockNextSlot();       // chậu kế tiếp: hỏi mở khóa
    // chậu khóa xa hơn: nhãn "Locked" đã báo khi rê chuột
}

void MainWindow::goToPlay(int slot) {
    m_transition->play([this, slot] {
        selectSlot(slot);
        m_stack->setCurrentIndex(kScenePlay);
    });
}

void MainWindow::goToSlotSelect() {
    if (!m_inGame) return;
    m_transition->play([this] {
        m_stack->setCurrentIndex(kSceneSlots);
        m_slotScreen->update();
    });
}

void MainWindow::onPestClicked(int slotIndex, int pestIndex) {
    if (!m_player.removePest(slotIndex, static_cast<std::size_t>(pestIndex))) return;   // core: gỡ sâu + XP
    announce(QString("Pest removed! +%1 XP").arg(pg::cfg::kPestRemoveXp), m_player.takeRewards());
    refresh();
}

void MainWindow::plantSeedInto(int slotIndex) {
    // Hat lay tu tui do (mua o Shop): chi liet ke loai dang co
    QStringList items;
    std::vector<std::string> ids;
    for (const pg::SpeciesInfo& s : pg::speciesCatalog()) {
        const int n = m_player.inventory().count("seed_" + s.id);
        if (n <= 0) continue;
        items << QString("%1 x%2 (grows in %3 min)")
                     .arg(QString::fromStdString(s.displayName)).arg(n).arg(static_cast<int>(s.growMinutes));
        ids.push_back(s.id);
    }
    if (items.isEmpty()) {
        announce("You have no seeds. Buy some in the Shop!");
        return;
    }

    bool ok = false;
    const QString choice = QInputDialog::getItem(
        this, "Plant a seed", "Choose a seed from your bag:", items, 0, false, &ok);
    if (!ok) return;

    const std::string& speciesId = ids[static_cast<std::size_t>(items.indexOf(choice))];
    if (!m_player.plantSeed(slotIndex, speciesId)) {
        announce("Could not plant that seed.");
        return;
    }
    const pg::SpeciesInfo* sp = pg::PlantFactory::find(speciesId);
    announce(QString("Planted %1.").arg(sp ? QString::fromStdString(sp->displayName) : QString()));
    refresh();
}

void MainWindow::unlockNextSlot() {
    const int price = m_player.garden().nextSlotPrice();
    if (QMessageBox::question(this, "Unlock slot", QString("Unlock a new slot for %1 coins?").arg(price))
        != QMessageBox::Yes)
        return;
    if (!m_player.buyNextSlot()) {
        QMessageBox::information(this, "Unlock slot", "Not enough coins to unlock a slot.");   // đang ở màn chọn slot, không có thẻ thông báo
        return;
    }
    announce("New slot unlocked!");
    selectSlot(m_player.garden().unlockedCount() - 1);
}

void MainWindow::doWater() {
    if (!m_view || m_view->isWatering() || m_view->isFertilizing() || !selectedPlant()) return;
    m_waterSlot = m_selected;
    m_waterBtn->setEnabled(false);                  // khoá nút trong lúc tưới
    m_view->playWater();                            // nước thật được cộng khi waterPoured()
}

void MainWindow::doFertilize() {
    pg::Plant* p = selectedPlant();
    if (!m_view || m_view->isWatering() || m_view->isFertilizing()) return;
    if (!p || p->isWithered() || m_player.inventory().count(kFertilizerId) <= 0) return;

    if (p->wouldDieIfFertilized()) {   // lần thứ 4 trong 10 phút => cảnh báo trước khi chết
        const auto answer = QMessageBox::warning(
            this, "Careful!",
            "You fertilized this plant too many times in a short time.\n"
            "Fertilizing again will KILL it. Continue?",
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes) return;
    }
    m_fertSlot = m_selected;
    m_fertilizeBtn->setEnabled(false);              // khoá nút trong lúc bón
    m_view->playFertilize();                        // phân thật được trừ + cộng khi fertilizerLanded()
}

void MainWindow::doHarvest() {
    if (!selectedPlant()) return;
    const pg::HarvestResult r = m_player.harvest(m_selected);   // core: thu hoạch, cộng coins + XP, dọn slot nếu cần
    if (!r.success) {
        announce("Not ready to harvest yet.");
        return;
    }
    announce(QString("Harvested! +%1 coins, +%2 XP").arg(r.coins).arg(r.xp), m_player.takeRewards());
    refresh();
}

void MainWindow::doShovel() {
    const pg::Plant* p = selectedPlant();
    if (!p) return;
    if (!p->isWithered()
        && QMessageBox::question(this, "Remove plant", "Remove this plant? You will not get anything back.")
               != QMessageBox::Yes)
        return;
    m_player.shovel(m_selected);                    // core: dọn slot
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
