#pragma once
#include <QObject>
#include <QString>
#include <QTimer>

class QComboBox;
class QLabel;
class QProgressBar;
class QPushButton;
class QWidget;
namespace pg { class Plant; }

namespace ui {

class QuestBar;
class SlideHost;

// Dựng và cập nhật các thẻ HUD. Không chứa luật chơi: bấm nút chỉ phát signal.
class HudCards : public QObject {
    Q_OBJECT
public:
    explicit HudCards(QObject* parent = nullptr);

    // mỗi hàm build gọi đúng 1 lần
    QWidget* buildCoinCard();
    QWidget* buildHealthCard();
    QWidget* buildStatsCard();
    QWidget* buildToolsCard();
    QWidget* buildQuestCard();
    QWidget* buildIconBar();
    QWidget* buildActionRow();
    QWidget* buildMessageCard();
    QWidget* buildMenuButton();

    void setCoins(long long coins);
    void showPlant(const pg::Plant* p, bool unlocked, int fertilizer, bool busy);
    void lockWater();
    void lockFertilize();
    void lockShovel();
    void resetSpeed();
    void notify(const QString& message);   // trượt vào, 5 giây sau tự trượt ra
    void showDefaultTip();                 // lời nhắc mặc định (dùng khi vào màn chơi)
    void refitNotification();
    QuestBar* questBar() const { return m_questBar; }

signals:
    void waterClicked();
    void fertilizeClicked();
    void harvestClicked();
    void shovelClicked();
    void huntClicked();
    void indexClicked();
    void cameraClicked();
    void questsClicked();
    void slotsClicked();
    void shopClicked();
    void bagClicked();
    void menuClicked();
    void comingSoon(const QString& message);
    void speedChanged(double scale);

private:
    QLabel*       m_coinLabel = nullptr;
    QComboBox*    m_speedBox = nullptr;
    QLabel*       m_plantTitle = nullptr;
    QLabel*       m_plantInfo = nullptr;
    QProgressBar* m_waterBar = nullptr;
    QProgressBar* m_nutrientBar = nullptr;
    QProgressBar* m_healthBar = nullptr;
    QProgressBar* m_growthBar = nullptr;
    QPushButton*  m_huntBtn = nullptr;
    QPushButton*  m_indexBtn = nullptr;
    QPushButton*  m_cameraBtn = nullptr;
    QuestBar*     m_questBar = nullptr;
    QLabel*       m_messageLabel = nullptr;
    SlideHost*    m_slide = nullptr;
    QTimer        m_messageTimer;
    QPushButton*  m_waterBtn = nullptr;
    QPushButton*  m_fertilizeBtn = nullptr;
    QPushButton*  m_harvestBtn = nullptr;
    QPushButton*  m_shovelBtn = nullptr;
};

} // namespace ui
