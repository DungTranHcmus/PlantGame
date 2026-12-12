#pragma once
#include <QObject>
#include <QString>
#include <vector>
#include "core/BugHunt.h"      // pg::HuntResult
#include "core/LevelSystem.h"  // pg::LevelReward

class GameView;
class QWidget;
namespace pg { class Player; class Plant; }

namespace ui {

class HudCards;

inline constexpr const char* kFertilizerId = "fertilizer";

// Các hành động chơi: gọi core (Player) + hỏi xác nhận. Không đụng tới layout/HUD,
// kết quả báo ra ngoài bằng signal.
class GameActions : public QObject {
    Q_OBJECT
public:
    GameActions(pg::Player& player, GameView* view, HudCards* hud, QWidget* dialogParent,
                QObject* parent = nullptr);

    void setSelectedSlot(int index) { m_selected = index; }
    int  selectedSlot() const { return m_selected; }
    pg::Plant* selectedPlant() const;

public slots:
    void water();
    void fertilize();
    void harvest();
    void shovel();
    void plantSeed(int slotIndex);
    void unlockNextSlot();
    void onPestClicked(int slotIndex, int pestIndex);
    void claimQuest(int index);
    void claimAchievement(int index);   // index trong pg::achievementDefs()
    void onHuntReward(const pg::HuntResult& r);
    void onWaterPoured();        // từ GameView::waterPoured
    void onFertilizerLanded();   // từ GameView::fertilizerLanded
    void onShovelHit();          // từ GameView::shovelHit: lưỡi xẻng cắm xuống => dọn cây thật

signals:
    void message(const QString& text, const std::vector<pg::LevelReward>& rewards = {});
    void error(const QString& text);   // thao tác không hợp lệ: MainWindow phát sound Error + hiện Notification
    void changed();              // MainWindow::refresh
    void saveRequested();        // MainWindow::saveProgress
    void slotUnlocked(int index);

private:
    pg::Player& m_player;
    GameView*   m_view;
    HudCards*   m_hud;
    QWidget*    m_dialogParent;
    int         m_selected = 0;
    int         m_waterSlot = 0;   // chuyển từ MainWindow: ô đang được tưới
    int         m_fertSlot = 0;    // chuyển từ MainWindow: ô đang được bón
    int         m_shovelSlot = 0;  // ô đang bị đào (hoạt ảnh xẻng)
};

} // namespace ui