#pragma once
// Màn chơi + các lớp phủ (Shop, Bag, Quests, Pause, Bug Hunt) chồng lên nhau.
// Màn chơi (HUD) luôn nằm dưới; mở một lớp phủ = hiện nó lên trên cùng + focus (để phím Esc đóng được).
// Thay cho ~10 hàm open/close lặp lại cùng một khuôn trong MainWindow.
#include <QWidget>
#include <vector>

class QStackedLayout;

namespace ui {

class OverlayHost : public QWidget {
    Q_OBJECT
public:
    explicit OverlayHost(QWidget* base, QWidget* parent = nullptr);   // base = màn chơi (HUD), nằm dưới cùng

    void add(QWidget* overlay);              // đăng ký một lớp phủ (ẩn sẵn)
    void openOverlay(QWidget* overlay);      // hiện lên trên cùng + focus
    void closeOverlay(QWidget* overlay);     // ẩn + trở về màn chơi
    void closeAll();                         // ẩn tất cả lớp phủ
    bool anyOpen() const;                    // có lớp phủ nào đang hiện?

private:
    QStackedLayout*       m_layout = nullptr;
    QWidget*              m_base = nullptr;
    std::vector<QWidget*> m_overlays;
};

} // namespace ui
