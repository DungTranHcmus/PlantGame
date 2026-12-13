#include "MainWindow.h"
#include <QCloseEvent>
#include <QColor>
#include <QComboBox>
#include <QCursor>
#include <QDate>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFileDialog>
#include <QFrame>
#include <QKeyEvent>
#include <QLineEdit>
#include <QGridLayout>
#include <QIcon>
#include <QImage>
#include <QImageReader>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>
#include <QPixmap>
#include <QProgressBar>
#include <QPushButton>
#include <QResizeEvent>
#include <QScreen>
#include <QSettings>
#include <QStackedLayout>
#include <QStandardPaths>
#include <QVBoxLayout>
#include <cmath>
#include <vector>
#include "core/GameManager.h"
#include "core/PlantFactory.h"
#include "core/PlantQuery.h"
#include "core/SaveManager.h"
#include "ui/AuthOverlay.h"
#include "ui/BackgroundThemes.h"
#include "ui/BagOverlay.h"
#include <algorithm>
#include "ui/GameView.h"
#include "ui/HudScaler.h"
#include "ui/MusicPlayer.h"
#include "ui/OverlayHost.h"
#include "ui/PauseOverlay.h"
#include "ui/BugHuntOverlay.h"
#include "ui/AchievementOverlay.h"
#include "ui/AchievementToast.h"
#include "ui/QuestBar.h"
#include "ui/QuestOverlay.h"
#include "ui/IndexOverlay.h"
#include "ui/CameraOverlay.h"
#include "ui/PhotoCapture.h"
#include <QStringList>
#include "ui/PotSkins.h"
#include "ui/ShopOverlay.h"
#include "ui/SlotSelectScreen.h"
#include "ui/TransitionOverlay.h"
#include "ui/UiScale.h"
#include "ui/HudCards.h"
#include "ui/PlayerProfile.h"
#include "ui/GameActions.h"
#include "ui/SessionController.h"
#include "ui/SoundManager.h"
#include <QTimer>
namespace {

using ui::kFertilizerId;                      // định nghĩa nằm trong ui/GameActions.h
} // namespace
namespace {
struct GardenCounts { int pests = 0; int ready = 0; };

GardenCounts countGarden(const pg::Garden& g) {
    GardenCounts c;
    for (int i = 0; i < g.unlockedCount(); ++i) {
        const pg::Plant* p = g.slot(i).plant();
        if (!p) continue;
        c.pests += static_cast<int>(p->pests().size());
        if (pg::readyToHarvest(*p)) ++c.ready;
    }
    return c;
}
} // namespace
MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Plant Game");
    resize(1024, 640);
    setMinimumSize(900, 600);

    // Nhạc nền: phát lần lượt 3 bài rồi quay lại bài đầu
    m_music = new ui::MusicPlayer(QStringList{"qrc:/assets/music/bgm1.mp3",
                                              "qrc:/assets/music/bgm2.mp3",
                                              "qrc:/assets/music/bgm3.mp3"}, this);
    m_music->start();
    m_session = new ui::SessionController(m_player, this);
    m_profile = new ui::PlayerProfile(m_player, m_session->auth(), this, this);
    connect(m_profile, &ui::PlayerProfile::usernameChanged, this, [this](const QString& oldKey) {
        if (!m_session->renameUser(oldKey, m_profile->userKey())) {   // ghi save mới lỗi thì save cũ được giữ nguyên
            announceError("Could not save your progress!");
            QMessageBox::warning(this, "Username", "Could not write the save file.");
        }
    });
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

    m_hud = new ui::HudCards(this);

    m_actions = new ui::GameActions(m_player, m_view, m_hud, this, this);
    connect(m_actions, &ui::GameActions::message,       this, &MainWindow::announce);
    connect(m_actions, &ui::GameActions::error,         this, &MainWindow::announceError);
    connect(m_actions, &ui::GameActions::changed,       this, &MainWindow::refresh);
    connect(m_actions, &ui::GameActions::saveRequested, this, [this] { saveProgress(); });
    connect(m_actions, &ui::GameActions::slotUnlocked,  this, &MainWindow::selectSlot);
    connect(m_hud, &ui::HudCards::waterClicked,     m_actions, &ui::GameActions::water);
    connect(m_hud, &ui::HudCards::fertilizeClicked, m_actions, &ui::GameActions::fertilize);
    connect(m_hud, &ui::HudCards::harvestClicked,   m_actions, &ui::GameActions::harvest);
    connect(m_hud, &ui::HudCards::shovelClicked,    m_actions, &ui::GameActions::shovel);
    connect(m_hud, &ui::HudCards::huntClicked,      this, &MainWindow::openHunt);
    connect(m_hud, &ui::HudCards::questsClicked,    this, &MainWindow::openQuests);
    connect(m_hud, &ui::HudCards::indexClicked,     this, &MainWindow::openIndex);
    connect(m_hud, &ui::HudCards::cameraClicked,    this, &MainWindow::takePhoto);
    connect(m_hud, &ui::HudCards::slotsClicked,     this, &MainWindow::goToSlotSelect);
    connect(m_hud, &ui::HudCards::shopClicked,      this, &MainWindow::openShop);
    connect(m_hud, &ui::HudCards::bagClicked,       this, &MainWindow::openBag);
    connect(m_hud, &ui::HudCards::menuClicked,      this, &MainWindow::openPause);
    connect(m_hud, &ui::HudCards::comingSoon,       this, [this](const QString& msg) { announce(msg); });
    connect(m_hud, &ui::HudCards::speedChanged,     this, [this](double s) { m_clock.setTimeScale(s); });
    connect(m_view, &GameView::waterPoured,      m_actions, &ui::GameActions::onWaterPoured);
    connect(m_view, &GameView::waterPoured, this, [] {ui::SoundManager::instance().play(ui::Sfx::Water);});
    connect(m_view, &GameView::wateringFinished, this, &MainWindow::refresh);   // mở khoá các nút
    connect(m_view, &GameView::fertilizerLanded, m_actions, &ui::GameActions::onFertilizerLanded);

    connect(m_view, &GameView::fertilizingFinished, this, &MainWindow::refresh);   // mở khoá các nút
    connect(m_view, &GameView::shovelHit,           m_actions, &ui::GameActions::onShovelHit);
    connect(m_view, &GameView::shovelFinished,      this, &MainWindow::refresh);   // mở khoá các nút

    auto* topLeft = new QVBoxLayout;
    topLeft->setSpacing(12);
    topLeft->addWidget(m_profile->buildCard());
    topLeft->addWidget(m_hud->buildCoinCard(), 0, Qt::AlignLeft);
    topLeft->addWidget(m_hud->buildQuestCard(), 0, Qt::AlignLeft);     // Daily Quests: dưới thẻ coin như ảnh mẫu
    topLeft->addWidget(m_hud->buildMessageCard(), 0, Qt::AlignLeft);   // thanh Notification (trước đây ở góc dưới phải)
    topLeft->addStretch(1);
    root->addLayout(topLeft, 0, 0, Qt::AlignTop);

    // Trải qua cả 3 cột để căn đúng giữa cửa sổ (cột giữa bị lệch vì cột trái rộng hơn cột phải)
    root->addWidget(m_hud->buildHealthCard(), 0, 0, 1, 3, Qt::AlignTop | Qt::AlignHCenter);

    auto* topRight = new QVBoxLayout;
    topRight->setSpacing(8);
    topRight->addWidget(m_hud->buildStatsCard());
    topRight->addWidget(m_hud->buildToolsCard(), 0, Qt::AlignRight);   // thẻ tự co vừa 3 nút, không kéo giãn theo cột
    topRight->addStretch(1);
    root->addLayout(topRight, 0, 2, Qt::AlignTop);

    root->addWidget(m_hud->buildIconBar(), 2, 0, Qt::AlignBottom | Qt::AlignLeft);

    // Nút Menu (bánh răng): đứng riêng ở góc dưới phải, bấm để mở màn Pause
    root->addWidget(m_hud->buildMenuButton(), 2, 2, Qt::AlignBottom | Qt::AlignRight);
    // Hàng 4 nút trải qua cả 3 cột: cột giữa quá hẹp khi HUD phóng to nên trước đây nút Shovel bị cắt
    root->addWidget(m_hud->buildActionRow(), 2, 0, 1, 3, Qt::AlignBottom | Qt::AlignHCenter);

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
    m_overlays = new ui::OverlayHost(central);      // HUD nằm dưới, các lớp phủ (ẩn sẵn) hiện lên trên khi mở
    m_shop = new ui::ShopOverlay(m_player, pg::GameManager::instance().shop());
    m_overlays->add(m_shop);
    m_bag = new ui::BagOverlay(m_player, pg::GameManager::instance().shop());
    m_overlays->add(m_bag);
    m_questOverlay = new ui::QuestOverlay;
    m_overlays->add(m_questOverlay);
    m_achOverlay = new ui::AchievementOverlay;
    m_overlays->add(m_achOverlay);
    m_indexOverlay = new ui::IndexOverlay;
    m_overlays->add(m_indexOverlay);
    m_pause = new ui::PauseOverlay;
    m_overlays->add(m_pause);
    m_hunt = new ui::BugHuntOverlay(m_player);
    m_overlays->add(m_hunt);
    m_camera = new ui::CameraOverlay;
    m_overlays->add(m_camera);
    connect(m_camera, &ui::CameraOverlay::shutterClicked,  this, &MainWindow::shootPhoto);
    connect(m_camera, &ui::CameraOverlay::cancelRequested, this, &MainWindow::closeCamera);

    // Bấm sâu / chậu trống / cây chín ngay trên ảnh
    connect(m_view, &GameView::pestClicked, this, [this](int i) { m_actions->onPestClicked(m_selected, i); });
    connect(m_view, &GameView::emptyPotClicked, this, [this] {
        if (m_selected < m_player.garden().unlockedCount()) m_actions->plantSeed(m_selected);
    });
    connect(m_view, &GameView::plantClicked, this, [this] {
        const pg::Plant* p = selectedPlant();
        if (p && pg::readyToHarvest(*p)) m_actions->harvest();
    });

    // Mỗi lúc chỉ hiện 1 cảnh (StackOne); màn đen chuyển cảnh nằm trên cùng
    auto* stage = new QWidget;
    m_stack = new QStackedLayout(stage);
    m_stack->addWidget(loginScene);     // kSceneLogin
    m_stack->addWidget(m_slotScreen);   // kSceneSlots
    m_stack->addWidget(m_overlays);     // kScenePlay
    m_stack->setCurrentIndex(kSceneLogin);
    m_transition = new ui::TransitionOverlay(stage);
    m_toast = new ui::AchievementToast(stage);       // nằm trên mọi cảnh + lớp phủ, không chặn chuột
    connect(m_toast, &ui::AchievementToast::started, this, [](const QString&) {
        ui::SoundManager::instance().play(ui::Sfx::Achievement);
    });
    setCentralWidget(stage);

    connect(m_pause, &ui::PauseOverlay::resumeRequested, this, &MainWindow::closePause);
    connect(m_pause, &ui::PauseOverlay::logoutRequested, this, [this] { closePause(); logout(); });
    connect(m_pause, &ui::PauseOverlay::exitRequested,   this, &MainWindow::exitGame);
    // Thanh Music (0..100) -> âm lượng nhạc nền (MusicPlayer tự đổi sang thang log)
    m_music->setVolumePercent(m_pause->musicVolume());    // đồng bộ giá trị ban đầu của thanh trượt
    connect(m_pause, &ui::PauseOverlay::musicVolumeChanged, m_music, &ui::MusicPlayer::setVolumePercent);
   ui::SoundManager::instance().setVolumePercent(m_pause->soundVolume());   // đồng bộ giá trị ban đầu
    connect(m_pause, &ui::PauseOverlay::soundVolumeChanged,
    &ui::SoundManager::instance(), &ui::SoundManager::setVolumePercent);

    connect(m_shop, &ui::ShopOverlay::closeRequested, this, &MainWindow::closeShop);
    connect(m_shop, &ui::ShopOverlay::purchased,      this, &MainWindow::refresh);
    connect(m_shop, &ui::ShopOverlay::equipPotRequested,        this, &MainWindow::equipPot);
    connect(m_shop, &ui::ShopOverlay::equipBackgroundRequested, this, &MainWindow::equipBackground);

    connect(m_questOverlay, &ui::QuestOverlay::closeRequested, this, &MainWindow::closeQuests);
    connect(m_questOverlay, &ui::QuestOverlay::claimClicked, m_actions, &ui::GameActions::claimQuest);

    connect(m_achOverlay, &ui::AchievementOverlay::closeRequested, this, &MainWindow::closeAchievements);
    connect(m_achOverlay, &ui::AchievementOverlay::claimClicked, m_actions, &ui::GameActions::claimAchievement);
    connect(m_profile, &ui::PlayerProfile::achievementsRequested, this, &MainWindow::openAchievements);

    connect(m_indexOverlay, &ui::IndexOverlay::closeRequested, this, &MainWindow::closeIndex);

    connect(m_hunt, &ui::BugHuntOverlay::closeRequested,  this, &MainWindow::closeHunt);
    connect(m_hunt, &ui::BugHuntOverlay::rewardCollected,   m_actions, &ui::GameActions::onHuntReward);
    connect(m_bag, &ui::BagOverlay::closeRequested,             this, &MainWindow::closeBag);
    connect(m_bag, &ui::BagOverlay::equipPotRequested,          this, &MainWindow::equipPot);
    connect(m_bag, &ui::BagOverlay::equipBackgroundRequested,   this, &MainWindow::equipBackground);
    connect(m_bag, &ui::BagOverlay::plantSeedRequested,         this, &MainWindow::plantFromBag);
    connect(m_bag, &ui::BagOverlay::useFertilizerRequested,     this, [this] {
        closeBag();                                  // đóng Bag để thấy hoạt ảnh bón phân trên màn chơi
        m_actions->fertilize();
    });

    m_baseQss = QString::fromUtf8(R"(
        GameView QLabel { font-size: 14px; color: #2e5d46; }
        QFrame#card {
            background: rgba(200, 236, 214, 235);
            border: 3px solid #2e5d46; border-radius: 10px;
        }
        QLabel#cardTitle { font-size: 16px; font-weight: bold; }
        QLabel#statLabel { font-size: 13px; }
        QLabel#hint, QLabel#message { font-size: 12px; }
        QFrame#notiHeader {
            background: #5fb38a; border: none; border-bottom: 2px solid #2e5d46;
            border-top-left-radius: 7px; border-top-right-radius: 7px;
        }
        QLabel#notiTitle { font-size: 15px; font-weight: bold; color: white; }
        QPushButton#notiClose {
            background: #e0454b; color: white; font-size: 12px; font-weight: bold;
            border: 2px solid #7a1f24; border-radius: 11px; padding: 0px;
        }
        QPushButton#notiClose:hover { background: #ff6b70; }
        QLabel#coins  { font-size: 18px; font-weight: bold; color: #9a6b00; }
        QLabel#levelLabel { font-size: 14px; font-weight: normal; color: #2e5d46; }
        QPushButton#smallBtn { padding: 8px 6px; }
        QPushButton#avatar {
            background: rgba(255, 255, 255, 170);
            border: 2px solid #2e5d46; border-radius: 8px; padding: 0px;
        }
        QPushButton#avatar:hover { background: white; border-color: #e3b43c; }
        QLabel#avatarPreview {
            background: rgba(255, 255, 255, 200);
            border: 3px solid #2e5d46; border-radius: 12px;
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

        QDialog#profileDlg { background: #e8f8ee; border: 3px solid #2e5d46; }
        QLabel#profileTitle { font-size: 16px; font-weight: bold; color: #2e5d46; }
        QLabel#profileName  { font-size: 22px; font-weight: bold; color: #1f3d2e; }
        QPushButton#editNameBtn {
            background: transparent; border: none; border-radius: 6px; padding: 0px;
        }
        QPushButton#editNameBtn:hover { background: rgba(46, 93, 70, 40); }
        QPushButton#closeX {
            background: transparent; color: #2e5d46; border: none;
            font-size: 20px; padding: 0px;
        }
        QPushButton#closeX:hover { color: #c0392b; }
        QPushButton#profileBtn { font-size: 15px; padding: 12px 8px; }
        QPushButton#profileAchBtn { background: #e3b43c; color: #4a3200; font-size: 15px; padding: 12px 8px; }
        QPushButton#profileAchBtn:hover { background: #f0c75a; }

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
        QProgressBar#xpBar { background: rgba(255, 255, 255, 235); font-size: 10px; }
        QProgressBar#achBar::chunk      { background: #e3b43c; }
        QComboBox { font-size: 13px; padding: 2px 8px; }
    )");
    setStyleSheet(m_baseQss);
    m_hudScaler = std::make_unique<ui::HudScaler>(this, m_view, m_baseQss);
    applyUiScale();                    // ghi nhận kích thước gốc của HUD (hệ số 1.0 lúc mới dựng)


    connect(&m_timer, &QTimer::timeout, this, &MainWindow::onTick);
    m_timer.start(1000);

    selectSlot(0);
    announce("Welcome! Water your plant and harvest when it is ready.");
}

// ============================ Dựng UI (các thẻ HUD) ============================
// ============================ Tài khoản / phiên chơi ============================

// Tài khoản, file save, tự lưu: ui::SessionController. Ở đây chỉ nối kết quả với giao diện.
void MainWindow::onSignup(const QString& user, const QString& pass, const QString& starterId) {
    const ui::SessionResult r = m_session->signUp(user, pass, starterId);
    if (!r.ok) {
        m_auth->showError(r.error);
        return;
    }
    m_profile->beginSession(m_session->userKey(), pass);
    enterGame();
}

void MainWindow::onLogin(const QString& user, const QString& pass) {
    const ui::SessionResult r = m_session->logIn(user, pass);
    if (!r.ok) {
        m_auth->showError(r.error);
        return;
    }
    m_profile->beginSession(m_session->userKey(), pass);   // mật khẩu chỉ giữ trong RAM (xem PlayerProfile)
    enterGame();
}

void MainWindow::enterGame() {
    m_clock = pg::Clock();                          // đặt lại mốc tick và tốc độ x1
    m_hud->resetSpeed();
    m_session->beginPlaying();                      // offline + sâu + nhiệm vụ ngày (core tính)

    int pests = 0;
    for (int i = 0; i < m_player.garden().unlockedCount(); ++i)
        if (const pg::Plant* p = m_player.garden().slot(i).plant()) pests += static_cast<int>(p->pests().size());
    syncSoundBaseline();
    if (pests > 0) ui::SoundManager::instance().play(ui::Sfx::Pest);   // "Pests attacked while you were away!"
    selectSlot(0);
    applyBackground();
    m_profile->refreshAvatar();
    announce(pests > 0 ? "Pests attacked while you were away! Tap them to remove."
                       : "Welcome! Water your plants and harvest when they are ready.");

    // Màn đen quét trái -> phải, rồi sang cảnh chọn slot (ảnh 3)
    m_transition->play([this] {
        m_auth->hide();
        m_overlays->closeAll();
        m_stack->setCurrentIndex(kSceneSlots);
        m_slotScreen->update();
    });
}

void MainWindow::logout() {
    if (m_transition->isRunning()) return;
    m_hunt->abort();                                // dang choi Bat sau / chua bam Collect: nhan thuong truoc khi luu
    finishSession();                                // chốt offline + lưu, m_session->inGame() = false
    m_profile->endSession();

    // Màn đen che kín rồi mới dọn dữ liệu và quay về cảnh đăng nhập
    m_transition->play([this] {
        m_player = pg::Player("Guest");
        m_toast->clear();                           // bỏ các thông báo thành tích còn đang chờ của người chơi cũ
        syncSoundBaseline();
        m_overlays->closeAll();                     // ẩn Shop, Bag, Quests, Pause, Hunt
        m_paused = false;
        selectSlot(0);
        applyBackground();
        m_profile->refreshAvatar();
        m_auth->reset();
        m_auth->show();
        m_stack->setCurrentIndex(kSceneLogin);
    });
}

void MainWindow::openShop() {
    if (!m_session->inGame()) return;
    m_shop->open(m_selected);
    m_overlays->openOverlay(m_shop);
}

void MainWindow::closeShop() {
    m_overlays->closeOverlay(m_shop);
    refresh();
}

void MainWindow::openBag() {
    if (!m_session->inGame()) return;
    m_bag->open(m_selected);
    m_overlays->openOverlay(m_bag);
}

void MainWindow::closeBag() {
    m_overlays->closeOverlay(m_bag);
    refresh();
}

void MainWindow::openHunt() {
    if (!m_session->inGame()) return;
    m_hunt->open();                                 // ve man Intro + cap nhat dong ho cho
    m_overlays->openOverlay(m_hunt);
}

void MainWindow::closeHunt() {
    m_overlays->closeOverlay(m_hunt);
    refresh();
}

void MainWindow::openQuests() {
    if (!m_session->inGame()) return;
    m_questOverlay->setQuests(m_player.quests());
    m_overlays->openOverlay(m_questOverlay);
}

void MainWindow::closeQuests() {
    m_overlays->closeOverlay(m_questOverlay);
    refresh();
}

void MainWindow::openAchievements() {
    if (!m_session->inGame()) return;
    m_achOverlay->refresh(m_player);
    m_overlays->openOverlay(m_achOverlay);
}

void MainWindow::closeAchievements() {
    m_overlays->closeOverlay(m_achOverlay);
    refresh();
}

// Thành tích vừa đạt target (chưa báo) => xếp hàng hiện "New Achievement Unlock: <tên>". Mỗi thành tích chỉ báo 1 lần
// (cờ "đã báo" lưu trong file save), nhận thưởng thì bấm Claim ở màn Achievements.
void MainWindow::checkAchievements() {
    if (!m_session->inGame()) return;
    const auto& defs = pg::achievementDefs();
    for (int i : m_player.takeNewAchievements())
        m_toast->push(QString::fromLatin1(defs[static_cast<std::size_t>(i)].name));
}

// Bấm nút Camera trên HUD: vào chế độ chụp = khung cảnh sạch (không HUD) đóng băng + khung ngắm 4 góc.
// Bấm nút camera ở giữa phía dưới (shootPhoto) mới chụp thật; Esc / chuột phải để thoát.
void MainWindow::takePhoto() {
    if (!m_session->inGame() || !m_view) return;
    if (!selectedPlant()) {
        announce("Plant something first, then take a photo!");
        return;
    }
    m_camera->setFrame(ui::photo::grabScene(m_view));           // chụp khung sạch TRƯỚC khi phủ lớp camera lên
    m_overlays->openOverlay(m_camera);
}

void MainWindow::closeCamera() {
    m_overlays->closeOverlay(m_camera);
}

// Chụp thật: lấy khung đã đóng băng => thoát chế độ chụp => chớp trắng => hộp thoại lưu file.
void MainWindow::shootPhoto() {
    const QPixmap shot = m_camera->frame();
    const pg::Plant* plant = selectedPlant();
    const QString name = plant ? QString::fromStdString(plant->species().displayName) : QStringLiteral("Plant");
    closeCamera();
    ui::photo::flash(m_view);
    QTimer::singleShot(280, this, [this, shot, name] {           // đợi chớp trắng xong rồi mới hỏi nơi lưu
        QString path;
        switch (ui::photo::askAndSave(this, shot, name, &path)) {
        case ui::photo::SaveResult::Saved:     announce("Photo saved: " + QFileInfo(path).fileName()); break;
        case ui::photo::SaveResult::Failed:    announceError("Could not save the photo."); break;
        case ui::photo::SaveResult::Cancelled: break;
        }
    });
}

void MainWindow::openIndex() {
    if (!m_session->inGame()) return;
    m_indexOverlay->setCollection(m_player.collection());
    m_indexOverlay->open();                         // luôn bắt đầu ở trang lưới
    m_overlays->openOverlay(m_indexOverlay);
}

void MainWindow::closeIndex() {
    m_overlays->closeOverlay(m_indexOverlay);
    refresh();
}

void MainWindow::equipPot(const QString& potId) {
    if (m_player.equipPot(m_selected, potId.toStdString())) announce("Pot changed.");
    else announceError("Could not change the pot of this slot.");
    refresh();
}

void MainWindow::equipBackground(const QString& bgId) {
    if (m_player.equipBackground(bgId.toStdString())) { applyBackground(); announce("Background changed."); }
    else announceError("You do not own that background.");
}

void MainWindow::plantFromBag(const QString& speciesId) {
    const std::string id = speciesId.toStdString();
    if (!m_player.plantSeed(m_selected, id)) { announceError("Select an empty slot first."); return; }
    ui::SoundManager::instance().play(ui::Sfx::Plant);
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
    m_view->setPotSkin(QString(":/") + QString::fromStdString(asset), ui::potRimRow(asset), ui::potHangLift(asset));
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
    if (m_session->inGame()) {                          // lúc đăng xuất (m_session->inGame() = false) giữ nguyên nền login
        m_loginView->setBackground(t.login);
        QSettings("PlantGame", "PlantGame").setValue("ui/background", QString::fromStdString(bgId));
    }
}

void MainWindow::openPause() {
    if (!m_session->inGame() || m_paused) return;
    m_paused = true;                                // onTick bỏ qua thời gian trôi trong lúc Pause
    m_overlays->openOverlay(m_pause);
}

void MainWindow::closePause() {
    m_overlays->closeOverlay(m_pause);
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
    if (e->key() == Qt::Key_Escape && m_session->inGame() && !m_transition->isRunning() &&
        m_stack->currentIndex() == kScenePlay && !m_overlays->anyOpen()) {
        openPause();
        return;
    }
    QMainWindow::keyPressEvent(e);
}

void MainWindow::resizeEvent(QResizeEvent* e) {
    QMainWindow::resizeEvent(e);
    applyUiScale();
}

// Co giãn HUD theo cỡ cửa sổ: phần tính toán nằm trong ui::HudScaler;
// ở đây chỉ làm nốt các việc phụ thuộc cỡ mà HudScaler không biết (QuestBar tự có stylesheet riêng, avatar).
void MainWindow::applyUiScale() {
    if (!m_hudScaler) return;
    if (!m_hudScaler->apply(width(), height())) return;       // hệ số không đổi: không làm gì
    m_hud->questBar()->setUiScale(m_hudScaler->scale());
    m_profile->setUiScale(m_hudScaler->scale());                             // avatar dựng lại theo cỡ nút mới
    refitNotification();                          // thẻ Notification đổi cỡ => khung chứa tính lại
}

// Thẻ Notification vừa bị HudScaler co giãn: báo layout tính lại cỡ khung chứa nó.
void MainWindow::refitNotification() {
    m_hud->refitNotification();
}

double MainWindow::uiScale() const {
    const double s = m_hudScaler ? m_hudScaler->scale() : 0.0;
    return s > 0.0 ? s : 1.0;
}

bool MainWindow::saveProgress() {
    if (!m_session->inGame()) return false;
    const bool ok = m_session->save();
    if (!ok) announceError("Could not save your progress!");
    return ok;
}

void MainWindow::finishSession() {
    if (!m_session->endSession()) announceError("Could not save your progress!");
}

void MainWindow::closeEvent(QCloseEvent* e) {
    if (m_session->inGame()) {
        m_hunt->abort();                            // thoat khi dang choi Bat sau: van nhan thuong da bat
        finishSession();
    }
    e->accept();
}

// ============================ Vòng lặp & hiển thị ============================

void MainWindow::onTick() {
    if (!m_session->inGame()) return;                           // chưa đăng nhập: game tạm dừng
    if (m_paused) { m_clock.tick(); return; }        // Pause: bỏ phần thời gian trôi qua để không bị "nhảy" khi tiếp tục
    if (m_session->refreshDailyQuests())            // chơi xuyên qua 0h00
        announce("It's a new day! Fresh daily quests are available.");
    m_player.garden().advanceAll(m_clock.tick());   // online: rate 1.0, offline = false
    const GardenCounts now = countGarden(m_player.garden());
    if (now.pests > m_lastPests) ui::SoundManager::instance().play(ui::Sfx::Pest);
    if (now.ready > m_lastReady) ui::SoundManager::instance().play(ui::Sfx::Ready);
    m_lastPests = now.pests;
    m_lastReady = now.ready;
    if (m_session->autosaveDue()) saveProgress();   // tự lưu mỗi 30 giây
    refresh();
}

pg::Plant* MainWindow::selectedPlant() const {
    if (m_selected >= m_player.garden().unlockedCount()) return nullptr;
    return m_player.garden().slot(m_selected).plant();
}

void MainWindow::selectSlot(int index) {
    m_selected = index;
    m_actions->setSelectedSlot(index);
    refresh();
}

void MainWindow::refresh() {
    // --- thẻ hồ sơ ---
    m_hud->questBar()->setQuests(m_player.quests());
    if (m_questOverlay && m_questOverlay->isVisible()) m_questOverlay->setQuests(m_player.quests());   // mở sẵn: cập nhật theo giây
    if (m_indexOverlay && m_indexOverlay->isVisible()) m_indexOverlay->setCollection(m_player.collection());
    checkAchievements();
    if (m_achOverlay && m_achOverlay->isVisible()) m_achOverlay->refresh(m_player);
    m_profile->refresh();
    m_hud->setCoins(m_player.coins());

    applyPotSkin();                                            // chậu theo skin đang trang bị
    if (m_view)       m_view->setPlant(selectedPlant());       // vẽ cây trong chậu
    if (m_slotScreen) m_slotScreen->update();                  // nhãn Ready!/Withered trên kệ

    // --- bảng chỉ số + nút ---
    const bool busy = m_view && (m_view->isWatering() || m_view->isFertilizing() || m_view->isShoveling());
    m_hud->showPlant(selectedPlant(), m_selected < m_player.garden().unlockedCount(),
                     m_player.inventory().count(kFertilizerId), busy);
}
// ============================ Tương tác ============================

void MainWindow::onSlotClicked(int index) {
    const int unlocked = m_player.garden().unlockedCount();
    if (index < unlocked)       goToPlay(index);        // chậu đã mở: màn đen -> màn chơi
    else if (index == unlocked) m_actions->unlockNextSlot();       // chậu kế tiếp: hỏi mở khóa
    // chậu khóa xa hơn: nhãn "Locked" đã báo khi rê chuột
}

void MainWindow::goToPlay(int slot) {
    m_transition->play([this, slot] {
        selectSlot(slot);
        m_stack->setCurrentIndex(kScenePlay);
        m_hud->showDefaultTip();            // vào màn chơi: lời nhắc trượt vào, 5 giây sau trượt ra
    });
}

void MainWindow::goToSlotSelect() {
    if (!m_session->inGame()) return;
    m_transition->play([this] {
        m_stack->setCurrentIndex(kSceneSlots);
        m_slotScreen->update();
    });
}

void MainWindow::announce(const QString& text, const std::vector<pg::LevelReward>& rewards) {
    QString msg = text;
    if (!rewards.empty()) ui::SoundManager::instance().play(ui::Sfx::LevelUp);
    for (const pg::LevelReward& r : rewards) {
        msg += QString("  Level up! Lv %1: +%2 coins").arg(r.level).arg(r.coins);
        if (!r.itemId.empty()) msg += QString(" + 1 %1").arg(QString::fromStdString(r.itemId));
    }
    m_hud->notify(msg);
    // Thông báo mới => tiếng "ting". Trễ ~250ms để không chồng lên sound của hành động vừa làm
    // (Harvest/Plant/...). Có level up thì đã có sound LevelUp nên bỏ qua.
    if (rewards.empty())
        QTimer::singleShot(250, this, [] { ui::SoundManager::instance().play(ui::Sfx::Noti); });
}

void MainWindow::announceError(const QString& text) {
    ui::SoundManager::instance().play(ui::Sfx::Error);
    m_hud->notify(text);
}
void MainWindow::syncSoundBaseline() {
    const GardenCounts c = countGarden(m_player.garden());
    m_lastPests = c.pests;
    m_lastReady = c.ready;
}