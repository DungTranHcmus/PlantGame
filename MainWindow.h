#pragma once
#include <QMainWindow>
#include <QPixmap>
#include <QTimer>
#include <array>
#include <memory>
#include <vector>
#include "core/Clock.h"
#include "core/Player.h"
#include "ui/HudScaler.h"

class QComboBox;
class QLabel;
class QProgressBar;
class QPushButton;
class QStackedLayout;
class GameView;
namespace ui { class AuthOverlay; class ShopOverlay; class BagOverlay; class BugHuntOverlay; class SlotSelectScreen; class TransitionOverlay; class PauseOverlay; class QuestBar; class QuestOverlay; class AchievementOverlay; class AchievementToast; class IndexOverlay; class CameraOverlay; class MusicPlayer; class OverlayHost; class PlayerProfile; class HudCards; class GameActions; class SessionController;}

// 3 cảnh, nối nhau bằng hiệu ứng màn đen quét trái -> phải:
//   Đăng nhập (ảnh 1)  ->  Chọn slot: 5 chậu trên kệ (ảnh 3)  ->  Màn chơi 1 chậu (ảnh 2)
// Màn chơi kiểu HUD: các thẻ nhỏ ở các góc, cây trong chậu ở giữa, nút hành động ở dưới;
// Shop và Bag là lớp phủ nằm trên màn chơi.
// MainWindow chỉ nối UI với core/ (Player, Garden, Plant); không chứa luật chơi.
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;   // Esc ở màn chơi = mở Pause
    void resizeEvent(QResizeEvent* e) override;  // đổi cỡ cửa sổ => co giãn HUD

private:
    // tài khoản / phiên chơi
    void onLogin(const QString& user, const QString& pass);
    void onSignup(const QString& user, const QString& pass, const QString& starterId);
    void enterGame();
    void logout();
    void openPause();                            // nút Menu / phím Esc: tạm dừng game + hiện màn Pause
    void closePause();
    void applyUiScale();                         // co giãn HUD (chữ, thẻ, nút, icon) theo cỡ cửa sổ
    double uiScale() const;                      // hệ số co giãn hiện tại (>= 1.0 khi đã dựng xong)
    void refitNotification();                    // thẻ Notification tính lại cỡ sau khi HUD đổi scale (step 5: chuyển thành m_hud->refitNotification())
    void applyTheme(const std::string& bgId);   // đổi nền màn chọn slot + màn chơi (+ login nếu đang chơi)
    void exitGame();                             // hỏi lại rồi thoát (closeEvent tự lưu)
    void openShop();
    void closeShop();
    void openBag();
    void closeBag();
    void openHunt();                             // mini-game Bat sau
    void closeHunt();
    void openQuests();
    void closeQuests();
    void openAchievements();                     // màn Achievements (mở từ popup Profile)
    void closeAchievements();
    void checkAchievements();                    // thành tích vừa đạt target => hiện "New Achievement Unlock" trên màn hình
    void takePhoto();                            // bấm nút Camera trên HUD: vào chế độ chụp (khung ngắm)
    void shootPhoto();                           // bấm nút camera giữa-dưới: chụp + chớp + hỏi nơi lưu
    void closeCamera();                          // thoát chế độ chụp, không chụp
    void openIndex();                            // album suu tam cay
    void closeIndex();
    void equipPot(const QString& potId);          // dung chung cho Shop va Bag
    void equipBackground(const QString& bgId);
    void plantFromBag(const QString& speciesId);
    void applyPotSkin();                         // ve skin chau cua o dang chon
    void applyBackground();                      // ap dung nen dang trang bi (neu co anh)
    bool saveProgress();                         // ghi save + báo lỗi lên Notification (việc ghi do SessionController làm)
    void finishSession();                        // thoát phiên: chốt offline + lưu (logout, đóng cửa sổ)

    // vòng lặp & hiển thị
    void onTick();
    void refresh();
    pg::Plant* selectedPlant() const;
    void selectSlot(int index);

    // tương tác
    void onSlotClicked(int index);               // bấm 1 chậu ở màn chọn slot
    void goToPlay(int slot);                     // chuyển cảnh: chọn slot -> màn chơi
    void goToSlotSelect();                       // chuyển cảnh: màn chơi -> chọn slot
    void announce(const QString& text, const std::vector<pg::LevelReward>& rewards = {});
    void announceError(const QString& text);     // sound Error + Notification (lỗi / thao tác không hợp lệ)

    // dữ liệu (khai báo TRƯỚC widget: SlotSelectScreen giữ con trỏ tới garden)
    pg::Player m_player{"Player"};
    pg::Clock  m_clock;
    QTimer     m_timer;
    int        m_selected = 0;

    // đăng nhập: ui::SessionController lo tài khoản + file save; m_auth chỉ là màn đăng nhập
    ui::SessionController* m_session = nullptr;
    ui::AuthOverlay* m_auth = nullptr;
    ui::ShopOverlay* m_shop = nullptr;
    ui::BagOverlay*  m_bag = nullptr;
    GameView*        m_view = nullptr;
    QString          m_baseQss;               // stylesheet gốc (hệ số 1.0), co giãn lại mỗi khi đổi cỡ cửa sổ
    std::unique_ptr<ui::HudScaler> m_hudScaler;   // co giãn HUD theo cỡ cửa sổ (tạo sau khi dựng xong HUD)
    GameView*        m_loginView = nullptr;   // nền màn đăng nhập (đổi theo bộ nền đã dùng gần nhất)
    QStackedLayout*  m_stack = nullptr;       // các cảnh: login / chọn slot / màn chơi (mỗi lúc hiện 1 cảnh)
    ui::OverlayHost* m_overlays = nullptr;    // màn chơi: HUD ở dưới, Shop/Bag/Quests/Pause/Hunt hiện lên trên
    enum Scene { kSceneLogin = 0, kSceneSlots = 1, kScenePlay = 2 };   // thứ tự trong m_stack
    ui::SlotSelectScreen* m_slotScreen = nullptr;
    ui::TransitionOverlay* m_transition = nullptr;
    ui::PauseOverlay* m_pause = nullptr;
    ui::BugHuntOverlay* m_hunt = nullptr;
    ui::QuestOverlay* m_questOverlay = nullptr;    // màn nhiệm vụ đầy đủ
    ui::AchievementOverlay* m_achOverlay = nullptr;   // màn thành tích: danh sách + nút Claim
    ui::CameraOverlay*      m_camera = nullptr;       // chế độ chụp ảnh cây
    ui::AchievementToast*   m_toast = nullptr;        // thông báo nổi giữa màn hình khi đạt thành tích
    ui::IndexOverlay* m_indexOverlay = nullptr;    // màn Index (album sưu tầm cây)
    bool             m_paused = false;     // đang ở màn Pause: thời gian game đứng yên

    // nhạc nền (ui::MusicPlayer: phát lần lượt các bài, hết thì quay lại bài đầu)
    ui::MusicPlayer* m_music = nullptr;
    ui::PlayerProfile* m_profile = nullptr;
    ui::HudCards*    m_hud = nullptr;
    ui::GameActions* m_actions = nullptr;

    int m_lastPests = 0;     // số sâu / số cây chín ở nhịp trước, để biết khi nào có thêm
    int m_lastReady = 0;
    void syncSoundBaseline();
};