#pragma once
// Co giãn HUD theo cỡ cửa sổ (1024x640 = hệ số 1.0). Tách khỏi MainWindow.
#include <QPixmap>
#include <QString>

class QWidget;

namespace ui {

// Icon pixel-art 32x32 trong assets/ui/<file> (vd. "icons/ui_bag.png"); co về px bằng nearest để giữ nét.
// "builtin:bell" = chuông vẽ bằng code. Thiếu ảnh => QPixmap rỗng (nơi gọi tự quay về chữ).
QPixmap pixelPixmap(const QString& file, int px);

// Làm một lượt trên cây widget của HUD:
//  - stylesheet: nhân mọi "NNpx" (chữ, viền, bo góc, padding)
//  - widget cố định kích thước: nhân từ kích thước gốc (nhớ trong property nên không bị nhân dồn)
//  - layout: lề + khoảng cách; icon pixel: dựng lại từ ảnh 32px đúng cỡ mới (nearest, giữ nét)
// Overlay (Shop, Bag, Pause, Quest...) không nằm trong cây HUD nên không bị ảnh hưởng.
class HudScaler {
public:
    // styleTarget: widget được đặt stylesheet đã co giãn (MainWindow); hudRoot: gốc cây widget HUD
    HudScaler(QWidget* styleTarget, QWidget* hudRoot, QString baseQss);

    // true nếu hệ số vừa đổi (nơi gọi làm nốt các việc phụ thuộc cỡ: QuestBar, avatar...)
    bool   apply(int windowWidth, int windowHeight);
    double scale() const { return m_scale; }     // 0.0 trước lần apply đầu tiên

private:
    QWidget* m_styleTarget;
    QWidget* m_root;
    QString  m_baseQss;                          // stylesheet gốc (hệ số 1.0)
    double   m_scale = 0.0;
};

} // namespace ui
