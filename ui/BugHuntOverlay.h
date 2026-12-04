#pragma once
#include <QMouseEvent>
// Lop phu mini-game "Bat sau": Intro (luat + cho cooldown) -> Choi 30 giay -> Ket qua.
// Chi lo giao dien: luat choi nam trong core/BugHunt, MainWindow la noi cong thuong cho Player.
#include <QElapsedTimer>
#include <QPointF>
#include <QTimer>
#include <QWidget>
#include "core/BugHunt.h"

class QLabel;
class QStackedWidget;

namespace pg { class Player; }

namespace ui {

class HuntField;
class PixelButton;

class BugHuntOverlay : public QWidget {
    Q_OBJECT
public:
    explicit BugHuntOverlay(const pg::Player& player, QWidget* parent = nullptr);

    void open();     // ve man Intro, cap nhat cooldown; goi truoc show()
    void abort();    // goi khi dang xuat / thoat game: van ban dang choi hoac chua nhan thuong thi nhan luon

signals:
    void closeRequested();
    void rewardCollected(const pg::HuntResult& result);   // MainWindow cong coins + XP, bat dau cooldown

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override { e->accept(); }   // chan click xuong man hinh duoi
    void keyPressEvent(QKeyEvent* e) override;
    void showEvent(QShowEvent* e) override;
    void hideEvent(QHideEvent* e) override;

private:
    enum Page { kIntro = 0, kPlay = 1, kResult = 2 };

    QWidget* buildIntroPage();
    QWidget* buildPlayPage();
    QWidget* buildResultPage();

    void startRound();
    void tick();
    void onTap(const QPointF& fieldPos);
    void updateHud();
    void showResult();
    void refreshCooldown();
    void collect();

    const pg::Player& m_player;
    pg::BugHunt       m_game;
    bool              m_collected = true;    // true = khong co thuong nao dang cho nhan

    QStackedWidget* m_pages = nullptr;
    HuntField*      m_field = nullptr;
    PixelButton*    m_startBtn = nullptr;
    QLabel*         m_cooldown = nullptr;
    QLabel*         m_time = nullptr;
    QLabel*         m_score = nullptr;
    QLabel*         m_combo = nullptr;
    QLabel*         m_resultTitle = nullptr;
    QLabel*         m_resultBody = nullptr;

    QTimer          m_timer;
    QElapsedTimer   m_elapsed;
    int             m_introTicks = 0;
};

} // namespace ui
