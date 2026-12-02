#pragma once
#include <QHash>
#include <QPixmap>
#include <QPointF>
#include <QString>
#include <QWidget>
#include "CoverBackground.h"

namespace pg { class Plant; }

// Widget nền của game: tự vẽ ảnh nền phủ kín cửa sổ, các panel/nút là widget con đặt lên trên.
// Dùng cho 2 cảnh:
//   - Nền đăng nhập (ảnh 1)  : chỉ vẽ ảnh, không gọi enablePot().
//   - Màn chơi (ảnh 2)       : enablePot() -> vẽ cây + sâu vào chậu trên ảnh, bấm vào chậu/cây/sâu.
class GameView : public QWidget {
    Q_OBJECT
public:
    explicit GameView(QWidget* parent = nullptr);                              // nền đăng nhập
    explicit GameView(const QString& backgroundPath, QWidget* parent = nullptr);

    // Bật chế độ "một chậu". Toạ độ chuẩn hoá theo ảnh nền (0..1):
    //   baseCenter  = điểm giữa miệng chậu, nơi gốc cây đứng (x/ảnh rộng, y/ảnh cao)
    //   spriteWidth = bề rộng sprite cây / bề rộng ảnh
    void enablePot(const QPointF& baseCenter, double spriteWidth);

    // Đổi ảnh nền (đường dẫn Qt resource, dùng cho Background mua ở Shop).
    // Rỗng / không đọc được ảnh => về ảnh mặc định của chính widget này.
    void setBackground(const QString& resPath);
    void setPlant(const pg::Plant* plant);      // nullptr = chậu trống

signals:
    void plantClicked();            // bấm vào cây (hoặc chậu đang có cây)
    void emptyPotClicked();         // bấm vào chậu trống
    void pestClicked(int pestIndex);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e) override;

private:
    QRect spriteRect(const ui::CoverMap& cm) const;     // vùng vẽ sprite, toạ độ widget
    QRect potArea(const ui::CoverMap& cm) const;       // vùng bấm được: cây + thân chậu
    QPixmap spriteFor(const pg::Plant& plant);

    ui::CoverBackground m_bg;
    QString m_defaultPath;
    bool m_potEnabled = false;
    QPointF m_base{0.5, 0.5};
    double m_spriteW = 0.2;
    const pg::Plant* m_plant = nullptr;
    QHash<QString, QPixmap> m_spriteCache;
};
