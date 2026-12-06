#pragma once
// Man "Daily Quests" day du (mo khi bam vao QuestBar), cung kieu voi Shop / Bag:
// nen toi + khung giua man hinh, 3 dong nhiem vu, nut Close. Chi lo giao dien;
// nhan thuong that do MainWindow goi core (Player::claimQuest).
#include <QWidget>
#include <array>
#include "core/DailyQuests.h"

class QLabel;

namespace ui {

class PixelPanel;
class QuestRow;

class QuestOverlay : public QWidget {
    Q_OBJECT
public:
    explicit QuestOverlay(QWidget* parent = nullptr);

    void setQuests(const pg::DailyQuests& quests);   // goi khi mo va moi giay khi dang mo

signals:
    void closeRequested();
    void claimClicked(int index);

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override;   // bam ra ngoai khung = dong
    void keyPressEvent(QKeyEvent* e) override;       // Esc = dong

private:
    PixelPanel* m_panel = nullptr;
    QLabel*     m_reset = nullptr;
    std::array<QuestRow*, pg::DailyQuests::kCount> m_rows{};
};

} // namespace ui
