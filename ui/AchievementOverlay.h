#pragma once
// Man "Achievements" day du (mo tu popup Profile), cung kieu voi QuestOverlay:
// nen toi + khung giua man hinh, danh sach thanh tich cuon duoc, moi dong co nut Claim 3 trang thai
// (Locked / Ready / Claimed). Chi lo giao dien; nhan thuong that do MainWindow goi core (Player::claimAchievement).
#include <QWidget>
#include <vector>

class QLabel;
class QScrollArea;

namespace pg { class Player; }

namespace ui {

class PixelPanel;
class AchievementRow;

class AchievementOverlay : public QWidget {
    Q_OBJECT
public:
    explicit AchievementOverlay(QWidget* parent = nullptr);

    // Goi khi mo va moi giay khi dang mo. Thu tu: cho nhan thuong -> dang lam -> da nhan.
    void refresh(const pg::Player& player);

signals:
    void closeRequested();
    void claimClicked(int index);           // index trong pg::achievementDefs()

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override;   // bam ra ngoai khung = dong
    void keyPressEvent(QKeyEvent* e) override;       // Esc = dong

private:
    PixelPanel*                  m_panel = nullptr;
    QLabel*                      m_summary = nullptr;
    QScrollArea*                 m_scroll = nullptr;
    std::vector<AchievementRow*> m_rows;
};

} // namespace ui
