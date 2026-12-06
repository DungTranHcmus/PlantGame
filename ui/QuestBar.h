#pragma once
#include <QFrame>
#include "core/DailyQuests.h"

class QLabel;
class QMouseEvent;

namespace ui {

// Thanh "Daily Quests" thu gon (1 dong): icon + tieu de + [so nhiem vu co the nhan] + thoi gian toi 0h00.
// Bam vao thanh thi phat tin hieu clicked(); MainWindow mo QuestOverlay (man day du).
class QuestBar : public QFrame {
    Q_OBJECT
public:
    explicit QuestBar(QWidget* parent = nullptr);

    void setQuests(const pg::DailyQuests& quests);   // goi moi lan refresh (re)
    void setUiScale(double s);                       // chu/vien theo he so co gian cua cua so (xem UiScale.h)

signals:
    void clicked();

protected:
    void mouseReleaseEvent(QMouseEvent* e) override;

private:
    QLabel* m_badge = nullptr;    // vong vang: co bao nhiem vu dang cho nhan thuong
    QLabel* m_reset = nullptr;
};

} // namespace ui
