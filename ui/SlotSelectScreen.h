#pragma once
// Màn chọn slot (ảnh nền bg_slots.png): 5 chậu cây trên kệ là 5 slot, bấm vào chậu để chọn.
// Chỉ hiển thị và phát tín hiệu; MainWindow quyết định chuyển cảnh / mở khóa slot.
#include <QWidget>
#include "BackgroundThemes.h"
#include "CoverBackground.h"

namespace pg { class Garden; }

namespace ui {

class SlotSelectScreen : public QWidget {
    Q_OBJECT
public:
    // garden: con trỏ tới vườn của người chơi (MainWindow giữ, không được xóa trước widget này)
    explicit SlotSelectScreen(const pg::Garden* garden, QWidget* parent = nullptr);

    // Đổi ảnh nền + 5 vùng bấm theo bộ nền đang trang bị
    void setTheme(const BackgroundTheme& theme);

signals:
    void slotClicked(int index);     // bấm vào chậu thứ index (0..4), kể cả chậu đang khóa
    void logoutRequested();

protected:
    void paintEvent(QPaintEvent*) override;
    void mouseMoveEvent(QMouseEvent* e) override;
    void mousePressEvent(QMouseEvent* e) override;
    void leaveEvent(QEvent* e) override;

private:
    enum class State { Locked, NextToUnlock, Empty, Planted };

    State  stateOf(int index) const;
    QRect  hotspot(int index, const CoverMap& cm) const;   // vùng bấm của chậu, toạ độ widget
    int    hitTest(const QPoint& pos) const;               // -1 nếu không trúng chậu nào
    QString hoverText(int index, State st) const;

    const pg::Garden* m_garden;
    CoverBackground   m_bg;
    std::array<QRectF, pg::cfg::kMaxSlots> m_hot;   // vùng bấm, pixel ảnh gốc
    int               m_hover = -1;
};

} // namespace ui
