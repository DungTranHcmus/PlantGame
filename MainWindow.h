#pragma once
#include <QMainWindow>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QPixmap>
#include <QTimer>
#include <array>
#include <vector>
#include "core/AuthManager.h"
#include "core/Clock.h"
#include "core/Player.h"
#include "ui/QtPasswordHasher.h"

class QComboBox;
class QLabel;
class QProgressBar;
class QPushButton;
class QStackedLayout;
class GameView;
namespace ui { class AuthOverlay; class ShopOverlay; class BagOverlay; class BugHuntOverlay; class SlotSelectScreen; class TransitionOverlay; class PauseOverlay; class QuestBar; class QuestOverlay; }

// 3 cảnh, nối nhau bằng hiệu ứng màn đen quét trái -> phải:
//   Đăng nhập (ảnh 1)  ->  Chọn slot: 5 chậu trên kệ (ảnh 3)  ->  Màn chơi 1 chậu (ảnh 2)
// Màn chơi kiểu HUD: các thẻ nhỏ ở các góc, cây trong chậu ở giữa, nút hành động ở dưới;
// Shop và Bag là lớp phủ nằm trên màn chơi.
// MainWindow chỉ nối UI với core/ (Player, Garden, Plant); không chứa luật chơi.
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

    void setFullMode(bool on);                   // toàn màn hình thật (không viền, che cả taskbar) / cửa sổ thường
    bool fullMode() const { return m_fullMode; }

protected:
    void closeEvent(QCloseEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;   // Esc ở màn chơi = mở Pause, F11 = bật/tắt toàn màn hình
    void resizeEvent(QResizeEvent* e) override;  // đổi cỡ cửa sổ => co giãn HUD

private:
    // tài khoản / phiên chơi
    void onLogin(const QString& user, const QString& pass);
    void onSignup(const QString& user, const QString& pass, const QString& starterId);
    void enterGame(const QString& userKey);
    void logout();
    void openPause();                            // nút Menu / phím Esc: tạm dừng game + hiện màn Pause
    void closePause();
    void applyUiScale();                         // co giãn HUD (chữ, thẻ, nút, icon) theo cỡ cửa sổ
    void applyTheme(const std::string& bgId);   // đổi nền màn chọn slot + màn chơi (+ login nếu đang chơi)
    void exitGame();                             // hỏi lại rồi thoát (closeEvent tự lưu)
    void openShop();
    void closeShop();
    void openBag();
    void closeBag();
    void openHunt();                             // mini-game Bat sau
    void closeHunt();
    void onHuntReward(const pg::HuntResult& r);  // cong coins + XP, bat dau cooldown, luu game
    void openQuests();
    void closeQuests();
    void equipPot(const QString& potId);          // dung chung cho Shop va Bag
    void equipBackground(const QString& bgId);
    void plantFromBag(const QString& speciesId);
    void applyPotSkin();                         // ve skin chau cua o dang chon
    void applyBackground();                      // ap dung nen dang trang bi (neu co anh)
    bool saveProgress();
    QString savePath(const QString& userKey) const;

    // avatar người chơi (ảnh tự tải lên, lưu ở <AppData>/PlantGame/avatars/<user>.png)
    QString  avatarPath() const;                 // đường dẫn file avatar của người đang đăng nhập
    QPixmap  avatarPixmap(int size) const;       // avatar đã tải lên, hoặc avatar mặc định nếu chưa có
    void     refreshAvatar();                    // vẽ lại nút avatar trên thẻ profile
    void     openAvatarDialog();                 // bấm avatar: popup profile với 2 nút Account / Achievements
    bool     changeUsernameFlow(QWidget* parent);  // cây viết cạnh tên: đổi username (không hỏi lại mật khẩu)
    void     openAccountDialog();                // nút Account: ảnh lớn, username/password, đổi ảnh/mật khẩu

    // dựng UI
    QWidget* buildProfileCard();                 // trên trái: avatar, tên, level, XP
    QWidget* buildCoinCard();                    // trên trái: coins
    QWidget* buildHealthCard();                  // trên giữa: Health của cây đang chọn
    QWidget* buildStatsCard();                   // trên phải: tên cây + Water/Nutrient/Growth
    QWidget* buildToolsCard();                   // trên phải: Shovel + tốc độ demo
    QWidget* buildQuestCard();                   // trên phải: thanh Daily Quests thu gọn (bấm để mở)
    QWidget* buildIconBar();                     // dưới trái: Shop/Bag/Decor/Settings
    QWidget* buildActionRow();                   // dưới giữa: Water/Fertilize/Harvest
    QWidget* buildMessageCard();                 // trái, dưới coins: thanh Notification (thay cho status bar)

    // vòng lặp & hiển thị
    void onTick();
    void refresh();
    void openAchievementDialog();                // nút Achievements trong popup profile: danh sách nhiệm vụ + tiến độ
    pg::Plant* selectedPlant() const;
    void selectSlot(int index);

    // tương tác
    void onSlotClicked(int index);               // bấm 1 chậu ở màn chọn slot
    void goToPlay(int slot);                     // chuyển cảnh: chọn slot -> màn chơi
    void goToSlotSelect();                       // chuyển cảnh: màn chơi -> chọn slot
    void onPestClicked(int slotIndex, int pestIndex);
    void plantSeedInto(int slotIndex);
    void unlockNextSlot();
    void doWater();
    void doFertilize();
    void doHarvest();
    void claimQuest(int index);                  // nhận thưởng nhiệm vụ hằng ngày
    void doShovel();
    void announce(const QString& text, const std::vector<pg::LevelReward>& rewards = {});

    // dữ liệu (khai báo TRƯỚC widget: SlotSelectScreen giữ con trỏ tới garden)
    pg::Player m_player{"Player"};
    pg::Clock  m_clock;
    QTimer     m_timer;
    int        m_selected = 0;
    int        m_fertSlot = 0;                   // ô đang được bón phân (hoạt ảnh)
    int        m_waterSlot = 0;                  // ô đang được tưới (hoạt ảnh)

    // đăng nhập (m_hasher phải khai báo TRƯỚC m_authManager: AuthManager giữ tham chiếu tới nó)
    QtPasswordHasher m_hasher;
    pg::AuthManager  m_authManager;
    ui::AuthOverlay* m_auth = nullptr;
    ui::ShopOverlay* m_shop = nullptr;
    ui::BagOverlay*  m_bag = nullptr;
    GameView*        m_view = nullptr;
    QString          m_baseQss;               // stylesheet gốc (hệ số 1.0), co giãn lại mỗi khi đổi cỡ cửa sổ
    double           m_uiScale = 0.0;
    bool             m_fullMode = false;
    QRect            m_normalGeom;            // vị trí/kích thước cửa sổ thường trước khi vào toàn màn hình
    bool             m_wasMaximized = false;  // trước khi vào toàn màn hình, cửa sổ đang phóng to tối đa?
    GameView*        m_loginView = nullptr;   // nền màn đăng nhập (đổi theo bộ nền đã dùng gần nhất)
    QStackedLayout*  m_stack = nullptr;       // các cảnh: login / chọn slot / màn chơi (mỗi lúc hiện 1 cảnh)
    QStackedLayout*  m_playStack = nullptr;   // trong màn chơi: HUD + Shop + Bag chồng lên nhau
    enum Scene { kSceneLogin = 0, kSceneSlots = 1, kScenePlay = 2 };   // thứ tự trong m_stack
    ui::SlotSelectScreen* m_slotScreen = nullptr;
    ui::TransitionOverlay* m_transition = nullptr;
    ui::PauseOverlay* m_pause = nullptr;
    ui::BugHuntOverlay* m_hunt = nullptr;
    QPushButton*     m_huntBtn = nullptr;
    ui::QuestBar*     m_questBar = nullptr;        // thanh thu gọn ở HUD
    ui::QuestOverlay* m_questOverlay = nullptr;    // màn nhiệm vụ đầy đủ
    bool             m_paused = false;     // đang ở màn Pause: thời gian game đứng yên

    // nhạc nền (phát lần lượt các bài trong m_playlist, hết thì quay lại bài đầu)
    QMediaPlayer* m_music = nullptr;
    QAudioOutput* m_audio = nullptr;
    QStringList   m_playlist;
    int           m_track = 0;
    bool             m_inGame = false;
    QString          m_userKey;            // tên đăng nhập viết thường, dùng làm tên file
    QString          m_sessionPassword;    // mật khẩu vừa gõ, chỉ giữ trong RAM để hiện ở hộp thoại tài khoản; xoá khi đăng xuất
    int              m_autosaveTicks = 0;

    // thanh trên
    QPushButton*  m_avatarBtn = nullptr;
    QLabel*       m_nameLabel = nullptr;
    QLabel*       m_levelLabel = nullptr;
    QProgressBar* m_xpBar = nullptr;
    QLabel*       m_coinLabel = nullptr;
    QComboBox*    m_speedBox = nullptr;

    // bảng chỉ số
    QLabel*       m_plantTitle = nullptr;
    QLabel*       m_plantInfo = nullptr;
    QProgressBar* m_waterBar = nullptr;
    QProgressBar* m_nutrientBar = nullptr;
    QProgressBar* m_healthBar = nullptr;
    QProgressBar* m_growthBar = nullptr;

    // thông báo
    QLabel* m_messageLabel = nullptr;
    QWidget* m_messageCard = nullptr;
    QTimer  m_messageTimer;

    // nút hành động
    QPushButton* m_waterBtn = nullptr;
    QPushButton* m_fertilizeBtn = nullptr;
    QPushButton* m_harvestBtn = nullptr;
    QPushButton* m_shovelBtn = nullptr;
};