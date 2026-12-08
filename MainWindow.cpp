#include "MainWindow.h"
#include <QCloseEvent>
#include <QColor>
#include <QComboBox>
#include <QCursor>
#include <QDate>
#include <QDialog>
#include <QDir>
#include <QFile>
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
#include <QPropertyAnimation>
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
#include "ui/PauseOverlay.h"
#include "ui/BugHuntOverlay.h"
#include "ui/QuestBar.h"
#include "ui/QuestOverlay.h"
#include <QAudio>
#include "ui/PotSkins.h"
#include "ui/ShopOverlay.h"
#include "ui/SlotSelectScreen.h"
#include "ui/TransitionOverlay.h"
#include "ui/UiScale.h"

namespace {

constexpr const char* kFertilizerId = "fertilizer";
constexpr int         kStartFertilizer = 3;   // tạm: khi chưa có Shop thì tặng sẵn vài bao phân
constexpr const char* kDefaultTip = "Take care of your plants!";
constexpr int         kNotificationMs = 5000;   // thời gian thẻ Notification hiện ra
constexpr int         kSideCardWidth = 240;   // chiều rộng thẻ ở cột trái/phải

// Khoá ngày theo GIỜ MÁY (đổi lúc 0h00): core/ không biết giờ nên MainWindow tính rồi đưa vào
int todayKey() { return static_cast<int>(QDate::currentDate().toJulianDay()); }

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

// Khung chứa thẻ Notification: thẻ con trượt ngang (từ trái vào / ra trái) trong vùng cắt của khung này,
// còn khung giữ nguyên chỗ trong layout nên các thẻ khác không bị giật.
class SlideHost : public QWidget {
public:
    explicit SlideHost(QWidget* card) : m_card(card) {
        card->setParent(this);
        card->move(0, 0);
        m_anim = new QPropertyAnimation(card, "pos", this);
        QObject::connect(m_anim, &QPropertyAnimation::finished, this, [this] { if (!m_open) hide(); });
        setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    }
    void slideIn() {
        if (m_open && isVisible()) return;
        const bool wasShown = !isHidden();               // đang trượt ra dở thì quay lại từ vị trí hiện tại
        const QPoint start = wasShown ? m_card->pos()
                                      : QPoint(-std::max(width(), m_card->sizeHint().width()), 0);
        m_open = true;
        m_anim->stop();
        show();
        updateGeometry();
        m_card->move(start);
        m_anim->setDuration(380);
        m_anim->setEasingCurve(QEasingCurve::OutCubic);
        m_anim->setStartValue(start);
        m_anim->setEndValue(QPoint(0, 0));
        m_anim->start();
    }
    void slideOut() {
        if (!m_open) return;
        m_open = false;
        m_anim->stop();
        m_anim->setDuration(260);
        m_anim->setEasingCurve(QEasingCurve::InCubic);
        m_anim->setStartValue(m_card->pos());
        m_anim->setEndValue(QPoint(-width() - 8, 0));
        m_anim->start();
    }
    void refit() { updateGeometry(); }
    QSize sizeHint() const override {
        // Thẻ có bề rộng cố định (đã scale): phải tôn trọng min/max của thẻ, vì sizeHint của layout bên trong
        // chỉ theo độ dài chữ (vd. "Take care of your plants!") và sẽ làm khung hẹp lại, cắt thẻ.
        const int w = std::clamp(m_card->sizeHint().width(), m_card->minimumWidth(), m_card->maximumWidth());
        int h = m_card->hasHeightForWidth() ? m_card->heightForWidth(w) : m_card->sizeHint().height();
        h = std::clamp(std::max(h, m_card->minimumSizeHint().height()), m_card->minimumHeight(), m_card->maximumHeight());
        return {w, h};
    }
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void resizeEvent(QResizeEvent* e) override {
        QWidget::resizeEvent(e);
        m_card->setGeometry(m_card->x(), 0, width(), height());
    }
    bool event(QEvent* e) override {
        // Thẻ con đổi cỡ (chữ dài, scale HUD) hoặc khung vừa hiện ra: tính lại cỡ. Lưu ý: khi HUD đang ẩn
        // (màn đăng nhập) Qt không gửi LayoutRequest, nên showEvent cũng phải báo lại.
        if (e->type() == QEvent::LayoutRequest || e->type() == QEvent::Show) updateGeometry();
        return QWidget::event(e);
    }

private:
    QWidget* m_card;
    QPropertyAnimation* m_anim = nullptr;
    bool m_open = true;
};

QProgressBar* makeBar(const QString& name) {
    auto* b = new QProgressBar;
    b->setObjectName(name);
    b->setRange(0, 100);
    b->setFormat("%v%");
    b->setFixedHeight(16);
    return b;
}

// Icon pixel-art 32x32 trong assets/ui/<file> (vd. "icons/ui_bag.png"); co về px bằng nearest để giữ nét.
// Thiếu ảnh => QPixmap rỗng (nơi gọi tự quay về chữ).
// Chuông thông báo vẽ bằng code (11x11, phóng nearest-neighbor) nên không cần thêm file ảnh.
QPixmap bellPixmap(int px) {
    static const char* kBell[11] = {
        "....ooo....", "...oyyyo...", "..oyyyyyo..", "..oyyyyyo..", "..oyyyyyo..", ".oyyyyyyyo.",
        ".oyyyyyyyo.", "oyyyyyyyyyo", "ooooooooooo", "....oyo....", ".....o....."};
    QImage img(11, 11, QImage::Format_ARGB32);
    img.fill(Qt::transparent);
    for (int y = 0; y < 11; ++y)
        for (int x = 0; x < 11; ++x) {
            const char c = kBell[y][x];
            if (c == 'o') img.setPixelColor(x, y, QColor("#7a4b00"));
            else if (c == 'y') img.setPixelColor(x, y, QColor("#ffd23f"));
        }
    return QPixmap::fromImage(img).scaled(px, px, Qt::KeepAspectRatio, Qt::FastTransformation);
}

QPixmap pixelPixmap(const QString& file, int px) {
    if (file == QLatin1String("builtin:bell")) return bellPixmap(px);
    const QPixmap pm(QStringLiteral(":/assets/ui/%1").arg(file));
    if (pm.isNull() || pm.width() == px) return pm;
    return pm.scaled(px, px, Qt::KeepAspectRatio, Qt::FastTransformation);
}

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

// Nút giữ chữ, thêm icon đứng trước chữ
void addButtonIcon(QPushButton* b, const QString& file, int px) {
    const QPixmap pm = pixelPixmap(file, px);
    if (pm.isNull()) return;
    b->setIcon(QIcon(pm));
    b->setIconSize(QSize(px, px));
    b->setProperty("pxIconFile", file);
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

// Achievement: tiến độ lấy thẳng từ dữ liệu người chơi đã có (level, sâu đã bắt, số chậu đã mở),
// đều chỉ tăng chứ không giảm nên không cần lưu thêm gì vào file save.
struct Achievement {
    const char* name;
    const char* desc;
    int         target;
    int       (*value)(const pg::Player&);
};

const std::vector<Achievement>& achievements() {
    static const std::vector<Achievement> list = {
        {"Green Thumb",     "Reach level 5",       5,  [](const pg::Player& p) { return p.progress().level; }},
        {"Master Gardener", "Reach level 10",      10, [](const pg::Player& p) { return p.progress().level; }},
        {"Bug Catcher",     "Catch 10 bugs",       10, [](const pg::Player& p) { return p.bugsCaught(); }},
        {"Bug Hunter",      "Catch 50 bugs",       50, [](const pg::Player& p) { return p.bugsCaught(); }},
        {"Landowner",       "Unlock 3 pots",       3,  [](const pg::Player& p) { return p.garden().unlockedCount(); }},
        {"Full Garden",     "Unlock all 5 pots",   pg::cfg::kMaxSlots,
                                                       [](const pg::Player& p) { return p.garden().unlockedCount(); }},
    };
    return list;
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
    topLeft->setSpacing(12);
    topLeft->addWidget(buildProfileCard());
    topLeft->addWidget(buildCoinCard(), 0, Qt::AlignLeft);
    topLeft->addWidget(buildQuestCard(), 0, Qt::AlignLeft);     // Daily Quests: dưới thẻ coin như ảnh mẫu
    topLeft->addWidget(buildMessageCard(), 0, Qt::AlignLeft);   // thanh Notification (trước đây ở góc dưới phải)
    topLeft->addStretch(1);
    root->addLayout(topLeft, 0, 0, Qt::AlignTop);

    // Trải qua cả 3 cột để căn đúng giữa cửa sổ (cột giữa bị lệch vì cột trái rộng hơn cột phải)
    root->addWidget(buildHealthCard(), 0, 0, 1, 3, Qt::AlignTop | Qt::AlignHCenter);

    auto* topRight = new QVBoxLayout;
    topRight->setSpacing(8);
    topRight->addWidget(buildStatsCard());
    topRight->addWidget(buildToolsCard());
    topRight->addStretch(1);
    root->addLayout(topRight, 0, 2, Qt::AlignTop);

    root->addWidget(buildIconBar(), 2, 0, Qt::AlignBottom | Qt::AlignLeft);

    // Nút Menu (bánh răng): đứng riêng ở góc dưới phải, bấm để mở màn Pause
    auto* menuBtn = new QPushButton("Menu");
    menuBtn->setObjectName("iconBtn");
    menuBtn->setFixedSize(44, 44);
    setIconOnly(menuBtn, "icons/ui_menu.png", 30, "Menu");
    connect(menuBtn, &QPushButton::clicked, this, &MainWindow::openPause);
    root->addWidget(menuBtn, 2, 2, Qt::AlignBottom | Qt::AlignRight);
    // Hàng 4 nút trải qua cả 3 cột: cột giữa quá hẹp khi HUD phóng to nên trước đây nút Shovel bị cắt
    root->addWidget(buildActionRow(), 2, 0, 1, 3, Qt::AlignBottom | Qt::AlignHCenter);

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
    m_questOverlay = new ui::QuestOverlay;
    m_playStack->addWidget(m_questOverlay);
    m_questOverlay->hide();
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
        setFullMode(on);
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

    connect(m_questOverlay, &ui::QuestOverlay::closeRequested, this, &MainWindow::closeQuests);
    connect(m_questOverlay, &ui::QuestOverlay::claimClicked,   this, &MainWindow::claimQuest);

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
    applyUiScale();                    // ghi nhận kích thước gốc của HUD (hệ số 1.0 lúc mới dựng)

    // Thông báo tự về lời nhắc mặc định sau 6 giây
    m_messageTimer.setSingleShot(true);
    connect(&m_messageTimer, &QTimer::timeout, this, [this] {
        static_cast<SlideHost*>(m_messageCard)->slideOut();   // hết 5 giây: thẻ Notification trượt ra và ẩn
    });

    connect(&m_timer, &QTimer::timeout, this, &MainWindow::onTick);
    m_timer.start(1000);

    selectSlot(0);
    announce("Welcome! Water your plant and harvest when it is ready.");
}

// ============================ Dựng UI (các thẻ HUD) ============================

QWidget* MainWindow::buildProfileCard() {
    Card c = makeCard();
    c.frame->setFixedWidth(272);                 // rộng hơn các thẻ khác như ảnh mẫu
    c.body->setContentsMargins(10, 8, 14, 8);

    auto* row = new QHBoxLayout;
    row->setSpacing(12);

    // Avatar: bấm vào để xem ảnh lớn và đổi ảnh (xem openAvatarDialog)
    m_avatarBtn = new QPushButton;
    m_avatarBtn->setObjectName("avatar");
    m_avatarBtn->setFixedSize(60, 60);
    m_avatarBtn->setCursor(Qt::PointingHandCursor);
    m_avatarBtn->setFocusPolicy(Qt::NoFocus);
    m_avatarBtn->setToolTip("Click to view / change your avatar");
    connect(m_avatarBtn, &QPushButton::clicked, this, &MainWindow::openAvatarDialog);
    refreshAvatar();
    row->addWidget(m_avatarBtn);

    auto* col = new QVBoxLayout;
    col->setSpacing(6);
    auto* nameRow = new QHBoxLayout;
    nameRow->setSpacing(8);
    m_nameLabel = new QLabel(QString::fromStdString(m_player.username()));
    m_nameLabel->setObjectName("cardTitle");
    m_levelLabel = new QLabel;
    m_levelLabel->setObjectName("levelLabel");   // "Lv 13" nằm sát bên phải tên, chữ thường
    nameRow->addWidget(m_nameLabel);
    nameRow->addWidget(m_levelLabel);
    nameRow->addStretch(1);
    m_xpBar = makeBar("xpBar");
    col->addStretch(1);
    col->addLayout(nameRow);
    col->addWidget(m_xpBar);
    col->addStretch(1);
    row->addLayout(col, 1);

    c.body->addLayout(row);
    return c.frame;
}

QWidget* MainWindow::buildCoinCard() {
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

QWidget* MainWindow::buildHealthCard() {
    Card c = makeCard();
    c.frame->setFixedWidth(340);                      // rộng hơn như ảnh mẫu
    m_healthBar = makeBar("healthBar");
    c.body->addWidget(statRow("Health", m_healthBar, "icons/ui_health.png"));
    return c.frame;
}

QWidget* MainWindow::buildStatsCard() {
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

QWidget* MainWindow::buildToolsCard() {
    Card c = makeCard();
    c.frame->setFixedWidth(250);                      // bằng thẻ chỉ số phía trên

    auto* row = new QHBoxLayout;
    row->setSpacing(8);

    m_speedBox = new QComboBox;
    m_speedBox->addItem("x1", 1.0);
    m_speedBox->addItem("x10", 10.0);
    m_speedBox->addItem("x60", 60.0);
    connect(m_speedBox, &QComboBox::currentIndexChanged, this, [this](int i) {
        m_clock.setTimeScale(m_speedBox->itemData(i).toDouble());   // tua nhanh để demo
    });

    row->addWidget(new QLabel("Speed"));
    row->addWidget(m_speedBox);
    row->addStretch(1);
    c.body->addLayout(row);

    m_huntBtn = new QPushButton("Bug Hunt");          // chữ chỉ hiện khi thiếu ảnh icon
    m_huntBtn->setObjectName("iconBtn");
    m_huntBtn->setFixedSize(48, 44);
    setIconOnly(m_huntBtn, "icons/ui_minigame.png", 32, "Bug Hunt");
    connect(m_huntBtn, &QPushButton::clicked, this, &MainWindow::openHunt);
    auto* huntRow = new QHBoxLayout;
    huntRow->addWidget(m_huntBtn);                    // nút Bug Hunt căn trái như ảnh mẫu
    huntRow->addStretch(1);
    c.body->addLayout(huntRow);
    return c.frame;
}

QWidget* MainWindow::buildQuestCard() {
    m_questBar = new ui::QuestBar;
    m_questBar->setFixedWidth(kSideCardWidth);
    connect(m_questBar, &ui::QuestBar::clicked, this, &MainWindow::openQuests);
    return m_questBar;
}

QWidget* MainWindow::buildIconBar() {
    Card c = makeCard();
    c.body->setContentsMargins(8, 6, 8, 6);          // thanh gọn hơn, vừa khít các nút
    auto* row = new QHBoxLayout;
    row->setSpacing(6);

    struct IconDef { const char* text; const char* message; const char* icon; };   // icon rỗng = nút chữ
    const IconDef defs[] = {
        {"Slots", "",                          "icons/ui_slots.png"},   // quay lại màn chọn chậu
        {"Shop",  "Shop is coming soon.",      "icons/ui_shop.png"},
        {"Bag",   "Bag is coming soon.",       "icons/ui_bag.png"},
        {"Decor", "Decorate is coming soon.",  ""},                     // chưa có icon: giữ chữ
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
    row->setSpacing(14);                // khe nhỏ giữa 4 nút

    m_waterBtn = new QPushButton("Water");
    m_waterBtn->setObjectName("waterBtn");
    m_fertilizeBtn = new QPushButton("Fertilize");
    m_fertilizeBtn->setObjectName("fertilizeBtn");
    m_harvestBtn = new QPushButton("Harvest");
    m_harvestBtn->setObjectName("harvestBtn");

    m_shovelBtn = new QPushButton("Shovel");        // trước đây nằm ở thẻ Speed bên phải
    m_shovelBtn->setObjectName("shovelBtn");
    connect(m_shovelBtn, &QPushButton::clicked, this, &MainWindow::doShovel);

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

    addButtonIcon(m_waterBtn,     "quest/quest_water.png",     24);
    addButtonIcon(m_fertilizeBtn, "quest/quest_fertilize.png", 24);
    addButtonIcon(m_harvestBtn,   "icons/ui_harvest.png",      24);
    addButtonIcon(m_shovelBtn,    "icons/ui_shovel.png",       24);
    for (QPushButton* b : {m_waterBtn, m_fertilizeBtn, m_harvestBtn, m_shovelBtn}) {
        b->setFixedSize(140, 56);       // cả 4 nút bằng nhau       // thấp hơn một chút để không che đáy chậu trên ảnh nền; rộng thêm chỗ cho icon
        row->addWidget(b);
    }
    return holder;
}

QWidget* MainWindow::buildMessageCard() {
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
    connect(close, &QPushButton::clicked, this, [this] { static_cast<SlideHost*>(m_messageCard)->slideOut(); });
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
    auto* host = new SlideHost(c.frame);              // thẻ trượt vào/ra từ mép trái
    m_messageCard = host;
    return host;
}

// ============================ Avatar người chơi ============================

QString MainWindow::avatarPath() const {
    // m_userKey đã được kiểm tra (chữ, số, _) lúc đăng ký nên dùng làm tên file là an toàn
    return dataDir("avatars") + "/" + m_userKey + ".png";
}

QPixmap MainWindow::avatarPixmap(int size) const {
    if (!m_userKey.isEmpty()) {
        QPixmap custom(avatarPath());
        if (!custom.isNull())
            return custom.scaled(size, size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    // Chưa có ảnh riêng: dùng avatar mặc định (khung cuối của cây khởi đầu)
    if (const pg::SpeciesInfo* sp = pg::PlantFactory::find(pg::starterCropId())) {
        QPixmap pm(QString::fromStdString(pg::framePath(*sp, sp->frameCount - 1)));
        if (!pm.isNull())
            return pm.scaled(size, size, Qt::KeepAspectRatio, Qt::FastTransformation);
    }
    return {};
}

void MainWindow::refreshAvatar() {
    if (!m_avatarBtn) return;
    const int px = std::max(32, m_avatarBtn->width() - 12);   // theo cỡ nút (nút được scale cùng HUD)
    m_avatarBtn->setIcon(QIcon(avatarPixmap(px)));
    m_avatarBtn->setIconSize(QSize(px, px));
}

void MainWindow::openAccountDialog() {
    if (!m_inGame || m_userKey.isEmpty()) return;   // chỉ xem được khi đã đăng nhập

    QDialog dlg(this);
    dlg.setWindowTitle("Account");
    dlg.setMinimumWidth(ui::scaled(440, m_uiScale));   // rộng ra để các nút không bị cắt chữ
    auto* lay = new QVBoxLayout(&dlg);
    lay->setSpacing(10);

    auto* preview = new QLabel;
    preview->setObjectName("avatarPreview");
    preview->setFixedSize(236, 236);
    preview->setAlignment(Qt::AlignCenter);
    lay->addWidget(preview, 0, Qt::AlignHCenter);

    // Thông tin tài khoản: chỉ đọc. Mật khẩu là bản vừa gõ trong phiên này (file tài khoản chỉ có hash)
    auto* userEdit = new QLineEdit(QString::fromStdString(m_player.username()));
    userEdit->setReadOnly(true);
    auto* passEdit = new QLineEdit(m_sessionPassword);
    passEdit->setReadOnly(true);
    passEdit->setEchoMode(QLineEdit::Password);
    auto* showBtn = new QPushButton("Show");
    showBtn->setCheckable(true);
    showBtn->setObjectName("smallBtn");
    showBtn->ensurePolished();
    showBtn->setText("Hide");                          // đo cả 2 chữ để nút không đổi cỡ khi bấm
    const int hideW = showBtn->sizeHint().width();
    showBtn->setText("Show");
    showBtn->setMinimumWidth(std::max(hideW, showBtn->sizeHint().width()) + 12);

    auto* userLbl = new QLabel("Username");
    userLbl->setObjectName("statLabel");
    auto* passLbl = new QLabel("Password");
    passLbl->setObjectName("statLabel");
    auto* passRow = new QHBoxLayout;
    passRow->addWidget(passEdit, 1);
    passRow->addWidget(showBtn);
    lay->addWidget(userLbl);
    lay->addWidget(userEdit);
    lay->addWidget(passLbl);
    lay->addLayout(passRow);

    connect(showBtn, &QPushButton::toggled, &dlg, [=](bool on) {
        passEdit->setEchoMode(on ? QLineEdit::Normal : QLineEdit::Password);
        showBtn->setText(on ? "Hide" : "Show");
    });

    auto* changePassBtn = new QPushButton("Change password...");
    lay->addWidget(changePassBtn);

    auto* uploadBtn = new QPushButton("Upload image...");
    auto* resetBtn  = new QPushButton("Use default");
    auto* closeBtn  = new QPushButton("Close");
    lay->addWidget(uploadBtn);
    lay->addWidget(resetBtn);
    lay->addWidget(closeBtn);

    auto refreshUi = [&] {
        preview->setPixmap(avatarPixmap(220));
        resetBtn->setEnabled(QFile::exists(avatarPath()));   // chưa có ảnh riêng thì không cần nút này
        refreshAvatar();                                      // thẻ profile đổi theo ngay
    };
    refreshUi();

    connect(uploadBtn, &QPushButton::clicked, &dlg, [&] {
        const QString file = QFileDialog::getOpenFileName(
            &dlg, "Choose an avatar image",
            QStandardPaths::writableLocation(QStandardPaths::PicturesLocation),
            "Images (*.png *.jpg *.jpeg *.bmp *.gif *.webp);;All files (*)");
        if (file.isEmpty()) return;                           // người chơi bấm Cancel

        QImageReader reader(file);
        reader.setAutoTransform(true);                        // xoay đúng chiều ảnh chụp từ điện thoại
        QImage img = reader.read();
        if (img.isNull()) {
            QMessageBox::warning(&dlg, "Avatar", "Could not read this image:\n" + reader.errorString());
            return;
        }
        // Cắt vuông ở giữa rồi thu về 256x256 để avatar luôn nhẹ và không bị méo
        const int side = std::min(img.width(), img.height());
        img = img.copy((img.width() - side) / 2, (img.height() - side) / 2, side, side)
                 .scaled(256, 256, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        if (!img.save(avatarPath(), "PNG")) {
            QMessageBox::warning(&dlg, "Avatar", "Could not save the avatar.");
            return;
        }
        refreshUi();
    });

    connect(resetBtn, &QPushButton::clicked, &dlg, [&] {
        QFile::remove(avatarPath());
        refreshUi();
    });
    connect(changePassBtn, &QPushButton::clicked, &dlg, [&] {
        bool ok = false;
        const QString oldPw = QInputDialog::getText(&dlg, "Change password", "Current password:",
                                                    QLineEdit::Password, {}, &ok);
        if (!ok) return;
        const QString newPw = QInputDialog::getText(&dlg, "Change password", "New password (6-64 characters):",
                                                    QLineEdit::Password, {}, &ok);
        if (!ok) return;
        switch (m_authManager.changePassword(m_userKey.toStdString(), oldPw.toStdString(), newPw.toStdString())) {
            case pg::AuthResult::Ok:
                m_sessionPassword = newPw;
                passEdit->setText(newPw);
                QMessageBox::information(&dlg, "Password", "Password changed.");
                break;
            case pg::AuthResult::WrongPassword:
                QMessageBox::warning(&dlg, "Password", "Current password is wrong.");
                break;
            default:
                QMessageBox::warning(&dlg, "Password", "New password must be 6-64 characters.");
                break;
        }
    });
    connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);

    dlg.exec();
}

// Đổi username (gọi từ cây viết trong popup profile). Không hỏi lại mật khẩu: dùng mật khẩu của phiên đăng nhập.
// Trả về true nếu đã đổi xong.
bool MainWindow::changeUsernameFlow(QWidget* parent) {
    if (!m_inGame || m_userKey.isEmpty()) return false;

    bool ok = false;
    const QString typed = QInputDialog::getText(parent, "Change username",
                                                "New username (3-20 letters, digits or _):",
                                                QLineEdit::Normal, QString::fromStdString(m_player.username()), &ok)
                              .trimmed();
    if (!ok || typed.isEmpty()) return false;
    const QString& pw = m_sessionPassword;           // mật khẩu đã gõ lúc đăng nhập, khỏi hỏi lại

    const QString oldKey = m_userKey;
    const QString newKey = typed.toLower();           // tài khoản không phân biệt hoa thường
    switch (m_authManager.changeUsername(oldKey.toStdString(), newKey.toStdString(), pw.toStdString())) {
        case pg::AuthResult::Ok: break;
        case pg::AuthResult::WrongPassword:
            QMessageBox::warning(parent, "Username", "Password is wrong.");
            return false;
        case pg::AuthResult::UsernameTaken:
            QMessageBox::warning(parent, "Username", "This username is already taken.");
            return false;
        default:
            QMessageBox::warning(parent, "Username", "Username must be 3-20 letters, digits or _.");
            return false;
    }

    if (newKey != oldKey) {
        // File tài khoản đã được đổi tên; đổi nốt avatar rồi ghi save sang tên mới
        const QString oldAvatar = avatarPath();
        m_userKey = newKey;
        if (QFile::exists(oldAvatar)) QFile::rename(oldAvatar, avatarPath());
        m_player.setUsername(typed.toStdString());
        if (saveProgress()) QFile::remove(savePath(oldKey));   // save mới ghi được thì mới xoá save cũ
        else QMessageBox::warning(parent, "Username", "Could not write the save file.");
    } else {
        m_player.setUsername(typed.toStdString());            // chỉ đổi hoa/thường
        saveProgress();
    }
    m_nameLabel->setText(QString::fromStdString(m_player.username()));
    QMessageBox::information(parent, "Username", "Username changed.");
    return true;
}

// Icon cây viết (vẽ bằng code)
static QIcon pencilIcon(const QColor& color) {
    QPixmap pm(36, 36);                              // vẽ 2x cho nét mịn
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(color, 6, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(14, 22), QPointF(26, 10));    // thân bút
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawPolygon(QPolygonF({QPointF(6, 31), QPointF(8, 22), QPointF(15, 29)}));   // đầu bút
    return QIcon(pm);
}

// Avatar cắt tròn + viền, dùng cho popup profile
static QPixmap roundAvatar(const QPixmap& src, int size) {
    QPixmap out(size, size);
    out.fill(Qt::transparent);
    QPainter p(&out);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    QPainterPath clip;
    clip.addEllipse(0, 0, size, size);
    p.setClipPath(clip);
    p.fillRect(out.rect(), QColor(255, 255, 255));
    if (!src.isNull()) {
        const QPixmap sc = src.scaled(size, size, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        p.drawPixmap((size - sc.width()) / 2, (size - sc.height()) / 2, sc);
    }
    p.setClipping(false);
    p.setPen(QPen(QColor("#2e5d46"), 4));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(2, 2, size - 4, size - 4);
    return out;
}

// Bấm avatar: popup profile (banner + avatar + tên) với 2 nút: Account / Achievements
void MainWindow::openAvatarDialog() {
    if (!m_inGame || m_userKey.isEmpty()) return;   // chỉ mở được khi đã đăng nhập

    constexpr int kHeader = 44, kBanner = 84, kAvatar = 88, kInfoRow = 56;
    const int kW = ui::scaled(470, m_uiScale);     // rộng hơn để nút "Achievements (n/m)" không bị cắt chữ, theo cỡ chữ đã scale

    QDialog dlg(this);
    dlg.setObjectName("profileDlg");
    dlg.setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    dlg.setFixedWidth(kW);

    auto* lay = new QVBoxLayout(&dlg);
    lay->setContentsMargins(3, 0, 3, 14);           // 3px chừa chỗ cho viền
    lay->setSpacing(0);

    // --- Thanh tiêu đề: "Account info" + nút X ---
    auto* header = new QHBoxLayout;
    header->setContentsMargins(16, 0, 10, 0);
    auto* title = new QLabel("Account info");
    title->setObjectName("profileTitle");
    auto* closeX = new QPushButton(QString::fromUtf8("\xE2\x9C\x95"));
    closeX->setObjectName("closeX");
    closeX->setCursor(Qt::PointingHandCursor);
    closeX->setFocusPolicy(Qt::NoFocus);
    closeX->setFixedSize(30, 30);
    header->addWidget(title);
    header->addStretch(1);
    header->addWidget(closeX);
    auto* headerW = new QWidget;
    headerW->setFixedHeight(kHeader);
    headerW->setLayout(header);
    lay->addWidget(headerW);

    // --- Banner: cắt từ ảnh nền màn chơi (không có thì dùng màu xanh) ---
    auto* banner = new QLabel;
    banner->setFixedSize(kW - 6, kBanner);
    QPixmap bg(QStringLiteral(":/assets/ui/bg_play.png"));
    if (!bg.isNull()) {
        QPixmap sc = bg.scaledToWidth(kW - 6, Qt::SmoothTransformation);
        banner->setPixmap(sc.copy(0, 0, kW - 6, kBanner));
    } else {
        banner->setStyleSheet("background:#7FD1B0;");
    }
    lay->addWidget(banner);

    // --- Hàng tên + level (bên phải avatar) ---
    auto* info = new QVBoxLayout;
    info->setContentsMargins(16 + kAvatar + 12, 6, 16, 0);
    info->setSpacing(0);
    auto* nameLbl = new QLabel(QString::fromStdString(m_player.username()));
    nameLbl->setObjectName("profileName");
    auto* lvLbl = new QLabel(QString("Level %1").arg(m_player.progress().level));
    lvLbl->setObjectName("hint");
    auto* editBtn = new QPushButton;
    editBtn->setObjectName("editNameBtn");
    editBtn->setIcon(pencilIcon(QColor("#2e5d46")));
    editBtn->setIconSize(QSize(18, 18));
    editBtn->setFixedSize(26, 26);
    editBtn->setCursor(Qt::PointingHandCursor);
    editBtn->setFocusPolicy(Qt::NoFocus);
    editBtn->setToolTip("Change username");
    auto* nameRow = new QHBoxLayout;
    nameRow->setSpacing(6);
    nameRow->addWidget(nameLbl);
    nameRow->addWidget(editBtn);
    nameRow->addStretch(1);
    info->addLayout(nameRow);
    info->addWidget(lvLbl);
    auto* infoW = new QWidget;
    infoW->setFixedHeight(kInfoRow);
    infoW->setLayout(info);
    lay->addWidget(infoW);

    // Avatar nằm đè lên mép dưới banner
    auto* avatarLbl = new QLabel(&dlg);
    avatarLbl->setFixedSize(kAvatar, kAvatar);
    avatarLbl->move(16, kHeader + kBanner - kAvatar / 2);
    avatarLbl->setAttribute(Qt::WA_TranslucentBackground);
    auto refreshPopupAvatar = [&] { avatarLbl->setPixmap(roundAvatar(avatarPixmap(kAvatar * 2), kAvatar)); };
    refreshPopupAvatar();
    avatarLbl->raise();

    // --- 2 nút: Account | Achievements ---
    int done = 0;
    for (const Achievement& a : achievements())
        if (a.value(m_player) >= a.target) ++done;

    auto* accountBtn = new QPushButton("Account");
    accountBtn->setObjectName("profileBtn");
    accountBtn->setCursor(Qt::PointingHandCursor);
    accountBtn->setFocusPolicy(Qt::NoFocus);
    auto* achBtn = new QPushButton(QString("Achievements (%1/%2)").arg(done).arg(static_cast<int>(achievements().size())));
    achBtn->setObjectName("profileAchBtn");          // màu vàng riêng (xem stylesheet)
    achBtn->setCursor(Qt::PointingHandCursor);
    achBtn->setFocusPolicy(Qt::NoFocus);

    auto* btnRow = new QHBoxLayout;
    btnRow->setContentsMargins(14, 8, 14, 0);
    btnRow->setSpacing(10);
    btnRow->addWidget(accountBtn, 1);
    btnRow->addWidget(achBtn, 1);
    lay->addLayout(btnRow);

    connect(closeX, &QPushButton::clicked, &dlg, &QDialog::accept);
    connect(accountBtn, &QPushButton::clicked, &dlg, [&] {
        openAccountDialog();                         // username / password như cũ
        refreshPopupAvatar();                        // lỡ đổi ảnh bên trong thì cập nhật luôn
    });
    connect(achBtn, &QPushButton::clicked, &dlg, [&] { openAchievementDialog(); });
    connect(editBtn, &QPushButton::clicked, &dlg, [&] {
        if (changeUsernameFlow(&dlg))
            nameLbl->setText(QString::fromStdString(m_player.username()));
    });

    dlg.exec();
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
    m_sessionPassword = pass;                       // chỉ giữ trong RAM (xem openAvatarDialog)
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
    m_sessionPassword = pass;                       // chỉ giữ trong RAM (xem openAvatarDialog)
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
    m_player.refreshQuests(todayKey(), pg::GameManager::instance().rng());   // ngày mới: 3 nhiệm vụ mới (nhiệm vụ đăng nhập xong sẵn)

    int pests = 0;
    for (int i = 0; i < m_player.garden().unlockedCount(); ++i)
        if (const pg::Plant* p = m_player.garden().slot(i).plant()) pests += static_cast<int>(p->pests().size());

    selectSlot(0);
    applyBackground();
    refreshAvatar();                                // avatar của tài khoản vừa đăng nhập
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
    m_sessionPassword.clear();                      // không giữ mật khẩu sau khi đăng xuất

    // Màn đen che kín rồi mới dọn dữ liệu và quay về cảnh đăng nhập
    m_transition->play([this] {
        m_player = pg::Player("Guest");
        m_shop->hide();
        m_bag->hide();
        m_questOverlay->hide();
        m_pause->hide();
        m_hunt->hide();
        m_paused = false;
        m_playStack->setCurrentIndex(0);
        selectSlot(0);
        applyBackground();
        refreshAvatar();                            // m_userKey đã xoá -> về avatar mặc định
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

void MainWindow::openQuests() {
    if (!m_inGame) return;
    m_questOverlay->setQuests(m_player.quests());
    m_questOverlay->show();
    m_playStack->setCurrentWidget(m_questOverlay);  // nằm trên màn chơi (StackAll)
    m_questOverlay->setFocus();                     // để phím Esc đóng được
}

void MainWindow::closeQuests() {
    m_questOverlay->hide();
    m_playStack->setCurrentIndex(0);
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
    m_pause->open(m_fullMode);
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
    if (e->key() == Qt::Key_F11) {                  // bật/tắt toàn màn hình ở mọi màn
        setFullMode(!m_fullMode);
        return;
    }
    // Esc khi đang chơi (không có Shop/Bag/Pause che, không đang chuyển cảnh) = mở Pause
    if (e->key() == Qt::Key_Escape && m_inGame && !m_transition->isRunning() &&
        m_stack->currentIndex() == kScenePlay && m_playStack->currentIndex() == 0) {
        openPause();
        return;
    }
    QMainWindow::keyPressEvent(e);
}

// Toàn màn hình = cửa sổ không viền phủ đúng kích thước màn hình (screen()->geometry() gồm cả vùng taskbar).
// Không dùng showFullScreen() vì trên Windows nó có lúc vẫn để lại thanh tiêu đề (—, ▢, X) và taskbar.
void MainWindow::setFullMode(bool on) {
    if (on == m_fullMode && isVisible()) return;
    if (on) {
        if (!m_fullMode) {                          // nhớ trạng thái để F11 lần nữa quay về đúng như cũ
            m_wasMaximized = isMaximized();
            m_normalGeom = m_wasMaximized ? normalGeometry() : geometry();
        }
        setWindowFlag(Qt::FramelessWindowHint, true);
        setGeometry(screen()->geometry());
        show();                                     // setWindowFlag ẩn cửa sổ nên phải show lại
        raise();
        activateWindow();
    } else {
        setWindowFlag(Qt::FramelessWindowHint, false);
        if (m_normalGeom.isValid()) setGeometry(m_normalGeom);
        if (m_wasMaximized) showMaximized(); else showNormal();
    }
    m_fullMode = on;
}

void MainWindow::resizeEvent(QResizeEvent* e) {
    QMainWindow::resizeEvent(e);
    applyUiScale();
}

// Co giãn HUD theo cỡ cửa sổ (1024x640 = 1.0). Làm một lượt trên cây widget của màn chơi:
//  - stylesheet: nhân mọi "NNpx" (chữ, viền, bo góc, padding)
//  - widget cố định kích thước: nhân từ kích thước gốc (nhớ trong property, nên không bị nhân dồn)
//  - layout: lề + khoảng cách; icon pixel: dựng lại từ ảnh 32px đúng cỡ mới (nearest, giữ nét)
// Overlay (Shop, Bag, Pause, Quest...) không nằm trong cây HUD nên không bị ảnh hưởng.
void MainWindow::applyUiScale() {
    if (!m_view) return;
    const double s = ui::uiScaleFor(width(), height());
    if (std::abs(s - m_uiScale) < 0.01) return;
    m_uiScale = s;

    setStyleSheet(ui::scaleQss(m_baseQss, s));
    if (m_questBar) m_questBar->setUiScale(s);

    auto base = [](QObject* o, const char* key, int current) {
        const QVariant v = o->property(key);
        if (v.isValid()) return v.toInt();
        o->setProperty(key, current);
        return current;
    };
    auto fixedLen = [](int mn, int mx) { return mn == mx && mx > 0 && mx < QWIDGETSIZE_MAX; };

    const auto widgets = m_view->findChildren<QWidget*>();
    for (QWidget* w : widgets) {
        const QSize mn = w->minimumSize(), mx = w->maximumSize();
        if (fixedLen(mn.width(), mx.width()))   w->setFixedWidth(ui::scaled(base(w, "uiBaseW", mx.width()), s));
        if (fixedLen(mn.height(), mx.height())) w->setFixedHeight(ui::scaled(base(w, "uiBaseH", mx.height()), s));

        const QString file = w->property("pxIconFile").toString();
        if (!file.isEmpty()) {                       // icon pixel-art: dựng lại đúng cỡ mới
            const int px = ui::scaled(w->property("pxIconPx").toInt(), s);
            const QPixmap pm = pixelPixmap(file, px);
            if (auto* lbl = qobject_cast<QLabel*>(w)) {
                lbl->setPixmap(pm);
            } else if (auto* btn = qobject_cast<QPushButton*>(w)) {
                btn->setIcon(QIcon(pm));
                btn->setIconSize(QSize(px, px));
            }
        }
    }

    auto scaleLayout = [&](QLayout* l) {
        const QMargins m = l->contentsMargins();
        l->setContentsMargins(ui::scaled(base(l, "uiML", m.left()), s),  ui::scaled(base(l, "uiMT", m.top()), s),
                              ui::scaled(base(l, "uiMR", m.right()), s), ui::scaled(base(l, "uiMB", m.bottom()), s));
        if (auto* g = qobject_cast<QGridLayout*>(l)) {
            if (g->horizontalSpacing() >= 0) g->setHorizontalSpacing(ui::scaled(base(g, "uiSH", g->horizontalSpacing()), s));
            if (g->verticalSpacing() >= 0)   g->setVerticalSpacing(ui::scaled(base(g, "uiSV", g->verticalSpacing()), s));
        } else if (l->spacing() >= 0) {
            l->setSpacing(ui::scaled(base(l, "uiSp", l->spacing()), s));
        }
    };
    if (m_view->layout()) scaleLayout(m_view->layout());
    for (QLayout* l : m_view->findChildren<QLayout*>()) scaleLayout(l);
    if (m_messageCard) static_cast<SlideHost*>(m_messageCard)->refit();   // thẻ Notification đổi cỡ => khung chứa tính lại
    refreshAvatar();                              // avatar dựng lại theo cỡ nút mới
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
    if (m_player.refreshQuests(todayKey(), pg::GameManager::instance().rng()))   // chơi xuyên qua 0h00
        announce("It's a new day! Fresh daily quests are available.");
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
    if (m_questBar) m_questBar->setQuests(m_player.quests());
    if (m_questOverlay && m_questOverlay->isVisible()) m_questOverlay->setQuests(m_player.quests());   // mở sẵn: cập nhật theo giây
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
    m_coinLabel->setText(QString::number(m_player.coins()));   // icon đồng xu đứng trước, tooltip "Coins"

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

// ============================ Achievement ============================

void MainWindow::openAchievementDialog() {
    QDialog dlg(this);
    dlg.setWindowTitle("Achievements");
    dlg.setMinimumWidth(340);
    auto* lay = new QVBoxLayout(&dlg);
    lay->setSpacing(8);

    for (const Achievement& a : achievements()) {
        const int cur = a.value(m_player);
        const bool done = cur >= a.target;

        Card c = makeCard();
        c.body->setSpacing(4);
        QString title = a.name;
        if (done) title += "  -  Completed!";
        auto* name = new QLabel(title);
        name->setObjectName("cardTitle");
        auto* desc = new QLabel(a.desc);
        desc->setObjectName("hint");
        auto* bar = makeBar("achBar");
        bar->setRange(0, a.target);
        bar->setValue(std::min(cur, a.target));
        bar->setFormat("%v / %m");
        c.body->addWidget(name);
        c.body->addWidget(desc);
        c.body->addWidget(bar);
        lay->addWidget(c.frame);
    }

    auto* closeBtn = new QPushButton("Close");
    connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
    lay->addWidget(closeBtn);
    dlg.exec();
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
        m_messageLabel->setText(kDefaultTip);                 // vào màn chơi: lời nhắc trượt vào, 5 giây sau trượt ra
        auto* host = static_cast<SlideHost*>(m_messageCard);
        host->refit();
        host->slideIn();
        m_messageTimer.start(kNotificationMs);
    });
}

void MainWindow::goToSlotSelect() {
    if (!m_inGame) return;
    m_transition->play([this] {
        m_stack->setCurrentIndex(kSceneSlots);
        m_slotScreen->update();
    });
}

void MainWindow::claimQuest(int index) {
    pg::QuestReward r;
    if (!m_player.claimQuest(index, r)) return;                    // core: kiểm tra xong/chưa nhận, cộng coins + XP
    announce(QString("Quest reward: +%1 coins, +%2 XP").arg(r.coins).arg(r.xp), m_player.takeRewards());
    saveProgress();                                                // chốt trạng thái "đã nhận" ngay, tránh nhận lại khi tắt đột ngột
    refresh();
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
    if (m_messageCard) {                        // có thông báo mới => trượt vào lại nếu người chơi đã bấm X
        auto* host = static_cast<SlideHost*>(m_messageCard);
        host->refit();
        host->slideIn();
    }
    m_messageTimer.start(kNotificationMs);   // thẻ chỉ hiện trong 5 giây rồi tự trượt ra
}