#pragma once
#include <QMainWindow>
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
class SlotWidget;
class GameView;
namespace ui { class AuthOverlay; class ShopOverlay; class BagOverlay; }

// Màn hình chính kiểu HUD: các thẻ nhỏ đặt ở 4 góc, 5 ô vườn ở giữa, nút hành động ở dưới.
// MainWindow chỉ nối UI với core/ (Player, Garden, Plant); không chứa luật chơi.
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* e) override;

private:
    // tài khoản / phiên chơi
    void onLogin(const QString& user, const QString& pass);
    void onSignup(const QString& user, const QString& pass, const QString& starterId);
    void enterGame(const QString& userKey);
    void logout();
    void doSettingsMenu();
    void openShop();
    void closeShop();
    void openBag();
    void closeBag();
    void equipPot(const QString& potId);          // dung chung cho Shop va Bag
    void equipBackground(const QString& bgId);
    void plantFromBag(const QString& speciesId);
    void applyBackground();                      // ap dung nen dang trang bi (neu co anh)
    bool saveProgress();
    QString savePath(const QString& userKey) const;

    // dựng UI
    QWidget* buildProfileCard();                 // trên trái: avatar, tên, level, XP
    QWidget* buildCoinCard();                    // trên trái: coins
    QWidget* buildHealthCard();                  // trên giữa: Health của cây đang chọn
    QWidget* buildStatsCard();                   // trên phải: tên cây + Water/Nutrient/Growth
    QWidget* buildToolsCard();                   // trên phải: Shovel + tốc độ demo
    QWidget* buildSlotRow(QWidget* parent);      // giữa: 5 ô vườn
    QWidget* buildIconBar();                     // dưới trái: Shop/Bag/Decor/Settings
    QWidget* buildActionRow();                   // dưới giữa: Water/Fertilize/Harvest
    QWidget* buildMessageCard();                 // dưới phải: thông báo (thay cho status bar)

    // vòng lặp & hiển thị
    void onTick();
    void refresh();
    pg::Plant* selectedPlant() const;
    void selectSlot(int index);

    // tương tác
    void onSlotClicked(int index);
    void onPestClicked(int slotIndex, int pestIndex);
    void plantSeedInto(int slotIndex);
    void unlockNextSlot();
    void doWater();
    void doFertilize();
    void doHarvest();
    void doShovel();
    void announce(const QString& text, const std::vector<pg::LevelReward>& rewards = {});

    // dữ liệu (khai báo TRƯỚC widget: SlotWidget giữ con trỏ tới garden)
    pg::Player m_player{"Player"};
    pg::Clock  m_clock;
    QTimer     m_timer;
    int        m_selected = 0;

    // đăng nhập (m_hasher phải khai báo TRƯỚC m_authManager: AuthManager giữ tham chiếu tới nó)
    QtPasswordHasher m_hasher;
    pg::AuthManager  m_authManager;
    ui::AuthOverlay* m_auth = nullptr;
    ui::ShopOverlay* m_shop = nullptr;
    ui::BagOverlay*  m_bag = nullptr;
    GameView*        m_view = nullptr;
    QStackedLayout*  m_stack = nullptr;
    bool             m_inGame = false;
    QString          m_userKey;            // tên đăng nhập viết thường, dùng làm tên file
    int              m_autosaveTicks = 0;

    // thanh trên
    QLabel*       m_nameLabel = nullptr;
    QLabel*       m_levelLabel = nullptr;
    QProgressBar* m_xpBar = nullptr;
    QLabel*       m_coinLabel = nullptr;
    QComboBox*    m_speedBox = nullptr;

    // vườn
    std::array<SlotWidget*, pg::cfg::kMaxSlots> m_slotWidgets{};

    // bảng chỉ số
    QLabel*       m_plantTitle = nullptr;
    QLabel*       m_plantInfo = nullptr;
    QProgressBar* m_waterBar = nullptr;
    QProgressBar* m_nutrientBar = nullptr;
    QProgressBar* m_healthBar = nullptr;
    QProgressBar* m_growthBar = nullptr;

    // thông báo
    QLabel* m_messageLabel = nullptr;
    QTimer  m_messageTimer;

    // nút hành động
    QPushButton* m_waterBtn = nullptr;
    QPushButton* m_fertilizeBtn = nullptr;
    QPushButton* m_harvestBtn = nullptr;
    QPushButton* m_shovelBtn = nullptr;
};
