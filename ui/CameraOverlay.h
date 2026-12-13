#pragma once
// Chế độ chụp ảnh: hiện khi bấm nút Camera trên HUD.
//   - Màn hình "đóng băng" ở khung cảnh sạch (nền + chậu + cây, không có HUD) -> thứ nhìn thấy chính là tấm ảnh sẽ lưu.
//   - 4 góc khung ngắm (translucent) như ảnh mẫu.
//   - Nút camera ở GIỮA phía dưới: bấm lần nữa để chụp thật. Esc / chuột phải = thoát, không chụp.
// Lớp này chỉ vẽ + phát tín hiệu; lưu file do MainWindow + ui/PhotoCapture lo.
#include <QPixmap>
#include <QWidget>

namespace ui {

class PixelButton;

class CameraOverlay : public QWidget {
    Q_OBJECT
public:
    explicit CameraOverlay(QWidget* parent = nullptr);

    void setFrame(const QPixmap& scene) { m_frame = scene; update(); }   // khung hình đóng băng (cũng là ảnh sẽ lưu)
    const QPixmap& frame() const { return m_frame; }

signals:
    void shutterClicked();          // bấm nút camera giữa-dưới: chụp
    void cancelRequested();         // Esc / chuột phải: thoát

protected:
    void paintEvent(QPaintEvent*) override;
    void resizeEvent(QResizeEvent*) override;
    void keyPressEvent(QKeyEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void hideEvent(QHideEvent*) override;

private:
    void layoutShutter();

    QPixmap      m_frame;
    PixelButton* m_shutter = nullptr;
};

} // namespace ui
