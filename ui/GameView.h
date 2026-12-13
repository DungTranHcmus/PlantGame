#pragma once
#include <QElapsedTimer>
#include <QHash>
#include <QPixmap>
#include <QPointF>
#include <QString>
#include <QTimer>
#include <QVector>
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

    // Nền mặc định NHƯNG không có chậu (ảnh nền gốc có chậu vẽ sẵn). Khi có skin chậu thì dùng nền này.
    void setCleanBackground(const QString& resPath);
    // Skin chậu (đường dẫn Qt resource, sprite nền trong suốt). rimRow = hàng pixel của sprite nơi gốc cây đứng.
    // hangLift = số hàng pixel nâng chậu lên khi treo (để 2 móc tròn của dây khuất sau thân chậu).
    void setPotSkin(const QString& resPath, double rimRow, double hangLift = 0);
    // Chế độ chậu treo: vẽ dây (sprite) từ dầm trần xuống miệng chậu, chậu lơ lửng, không đứng trên sàn.
    // Rỗng / không đọc được ảnh => tắt, chậu đứng trên sàn như cũ.
    void setHanging(const QString& ropeResPath);

    // Hoạt ảnh tưới nước (assets/water/water_0..5.png): bình nghiêng, nước rơi xuống gốc cây.
    // Phát waterPoured() đúng lúc nước bắt đầu rơi (MainWindow cộng nước thật), wateringFinished() khi xong.
    // Thiếu ảnh => bỏ qua hoạt ảnh, phát luôn cả 2 tín hiệu.
    void playWater();
    bool isWatering() const { return m_waterTimer.isActive(); }

    // Hoạt ảnh bón phân (bao phân cắt từ assets/effects/fertilize_fx.png, chuyển động dựng bằng code).
    // Phát fertilizerLanded() đúng lúc hạt chạm đất (bón phân thật), fertilizingFinished() khi xong.
    // Thiếu ảnh => phát luôn cả 2 tín hiệu.
    void playFertilize();
    bool isFertilizing() const { return m_fertTimer.isActive(); }

    // Hoạt ảnh xẻng đào (assets/ui/icons/ui_shovel.png, chuyển động dựng bằng code: nâng lên, bổ xuống,
    // hất đất). Phát shovelHit() đúng lúc lưỡi xẻng cắm xuống (MainWindow dọn cây thật), shovelFinished()
    // khi xong. Thiếu ảnh => phát luôn cả 2 tín hiệu.
    void playShovel();
    bool isShoveling() const { return m_shovelTimer.isActive(); }

signals:
    void shovelHit();
    void shovelFinished();
    void waterPoured();
    void wateringFinished();
    void fertilizerLanded();
    void fertilizingFinished();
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
    bool    skinVisible() const { return !m_potPm.isNull(); }
    bool    useCleanBg() const  { return skinVisible() && !m_customBg && !m_cleanBg.isNull(); }
    bool    hanging() const     { return !m_ropePm.isNull() && skinVisible(); }
    void    measureRim();                               // đo m_rimL/m_rimR từ m_potPm
    double  potTopImg() const;                          // mép trên sprite chậu, toạ độ ảnh nền
    double  potScaleImg() const;                        // px ảnh nền cho mỗi pixel sprite chậu
    QPointF baseImg() const;                            // gốc cây, toạ độ ảnh nền
    QRect   potSkinRect(const ui::CoverMap& cm) const;  // vùng vẽ chậu, toạ độ widget

    ui::CoverBackground m_bg;
    ui::CoverBackground m_cleanBg;
    bool m_customBg = false;           // đang dùng nền mua ở Shop
    QPixmap m_potPm;
    QPixmap m_ropePm;                  // dây treo (rỗng = chậu đứng)
    int     m_rimL = 0, m_rimR = 0;    // miệng chậu: cột pixel trái/phải của sprite tại hàng rimRow (đo từ ảnh)
    QString m_potPath;
    double  m_rimRow = 4;
    double  m_hangLift = 0;
    QString m_defaultPath;
    bool m_potEnabled = false;
    QPointF m_base{0.5, 0.5};
    double m_spriteW = 0.2;
    const pg::Plant* m_plant = nullptr;
    QHash<QString, QPixmap> m_spriteCache;

    void tickWater();
    QVector<QPixmap> m_waterFrames;      // nạp lần đầu khi tưới
    QTimer m_waterTimer;
    QElapsedTimer m_waterClock;
    int  m_waterFrame = 0;
    bool m_waterPoured = false;

    void tickShovel();
    void drawShovelFx(QPainter& p, const ui::CoverMap& cm);
    QPixmap m_shovelPm;
    QTimer m_shovelTimer;
    QElapsedTimer m_shovelClock;
    bool m_shovelHit = false;

    void tickFertilize();
    void drawFertilizeFx(QPainter& p, const QRect& sr);
    QPixmap m_fertBag;
    QTimer m_fertTimer;
    QElapsedTimer m_fertClock;
    bool m_fertLanded = false;
};
