#pragma once
// Nút dạng "tấm bảng" pixel-art: nền là ảnh PNG đã có sẵn icon bên trái, chữ nằm ở phần trống bên phải.
// Dùng cho 4 nút hành động (Water / Fertilize / Harvest / Shovel). Ảnh nằm trong assets/ui/buttons/.
//  - Ảnh được thu nhỏ đúng cỡ nút (giữ tỉ lệ, căn giữa) rồi lưu cache; đổi cỡ nút (HudScaler) thì dựng lại.
//  - Trạng thái: thường / rê chuột (sáng hơn) / đang bấm (tối hơn, lún 2px) / bị khoá (xám, chữ mờ).
//  - Chữ tự thu nhỏ cho vừa vùng trống (vd "Fertilize (3)"), có viền tối để dễ đọc trên mọi màu nền.
//  - Thiếu ảnh => vẽ nút thường để nút không biến mất.
#include <QColor>
#include <QFont>
#include <QFontMetrics>
#include <QImage>
#include <QPaintEvent>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QSize>
#include <QString>
#include <algorithm>

namespace ui {

struct PlateSpec {
    const char* file;        // tên file trong assets/ui/buttons/
    double textX0, textX1;   // vùng đặt chữ, tính theo tỉ lệ chiều RỘNG của ảnh
    double textCy;           // tâm dọc của chữ, tính theo tỉ lệ chiều CAO của ảnh
};

class PlateButton : public QPushButton {
public:
    PlateButton(const QString& text, const PlateSpec& spec, QWidget* parent = nullptr)
        : QPushButton(text, parent), m_spec(spec),
          m_src(QStringLiteral(":/assets/ui/buttons/%1").arg(QLatin1String(spec.file))) {
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_Hover, true);    // để rê chuột vào/ra thì vẽ lại
    }

protected:
    void paintEvent(QPaintEvent* e) override {
        if (m_src.isNull()) { QPushButton::paintEvent(e); return; }

        // Vùng vẽ ảnh: giữ tỉ lệ, căn giữa trong nút
        const qreal dpr = devicePixelRatioF();
        QSizeF fit(m_src.size());
        fit.scale(QSizeF(size()), Qt::KeepAspectRatio);
        const QSize target(std::max(1, qRound(fit.width() * dpr)), std::max(1, qRound(fit.height() * dpr)));
        if (target != m_cacheSize) {                       // đổi cỡ nút: bỏ cache cũ
            for (QPixmap& c : m_cache) c = QPixmap();
            m_cacheSize = target;
        }

        const State st = !isEnabled() ? Disabled : isDown() ? Pressed : underMouse() ? Hover : Normal;
        QPixmap& pm = m_cache[st];
        if (pm.isNull()) {
            pm = makeVariant(st, target);
            pm.setDevicePixelRatio(dpr);
        }

        QPainter p(this);
        p.setRenderHint(QPainter::TextAntialiasing);
        const QRectF r((width() - fit.width()) / 2.0,
                       (height() - fit.height()) / 2.0 + (isDown() ? 2.0 : 0.0),
                       fit.width(), fit.height());
        p.drawPixmap(r.topLeft(), pm);

        // Chữ: tự thu nhỏ cho vừa vùng trống bên phải icon
        const QRectF t(r.left() + r.width() * m_spec.textX0,
                       r.top() + r.height() * (m_spec.textCy - 0.22),
                       r.width() * (m_spec.textX1 - m_spec.textX0),
                       r.height() * 0.44);
        QFont f = font();
        int px = f.pixelSize();
        if (px <= 0) px = std::max(9, qRound(f.pointSizeF() * logicalDpiY() / 72.0));
        f.setPixelSize(px);
        while (px > 8 && QFontMetrics(f).horizontalAdvance(text()) > t.width()) f.setPixelSize(--px);
        p.setFont(f);

        const bool on = isEnabled();
        const int o = std::max(1, px / 14);                // độ dày viền chữ theo cỡ chữ
        p.setPen(QColor(25, 60, 45, on ? 230 : 150));
        for (int dx = -o; dx <= o; dx += o)
            for (int dy = -o; dy <= o; dy += o)
                if (dx || dy) p.drawText(t.translated(dx, dy), Qt::AlignCenter, text());
        p.setPen(on ? QColor(255, 255, 255) : QColor(225, 232, 226));
        p.drawText(t, Qt::AlignCenter, text());
    }

private:
    enum State { Normal = 0, Hover = 1, Pressed = 2, Disabled = 3 };

    // Ảnh gốc thu nhỏ đúng cỡ nút (làm mượt), rồi chỉnh sáng / tối / xám theo trạng thái
    QPixmap makeVariant(State st, const QSize& target) const {
        QImage img = m_src.toImage()
                         .scaled(target, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                         .convertToFormat(QImage::Format_ARGB32);
        for (int y = 0; y < img.height(); ++y) {
            QRgb* line = reinterpret_cast<QRgb*>(img.scanLine(y));
            for (int x = 0; x < img.width(); ++x) {
                const int a = qAlpha(line[x]);
                if (a == 0) continue;
                int r = qRed(line[x]), g = qGreen(line[x]), b = qBlue(line[x]);
                switch (st) {
                    case Hover:                                  // sáng thêm ~14%
                        r += (255 - r) * 14 / 100; g += (255 - g) * 14 / 100; b += (255 - b) * 14 / 100;
                        break;
                    case Pressed:                                // tối đi ~18%
                        r = r * 82 / 100; g = g * 82 / 100; b = b * 82 / 100;
                        break;
                    case Disabled: {                             // xám, tối nhẹ
                        const int gray = (r * 30 + g * 59 + b * 11) / 100;
                        r = (gray * 6 + r * 4) / 10 * 85 / 100;
                        g = (gray * 6 + g * 4) / 10 * 85 / 100;
                        b = (gray * 6 + b * 4) / 10 * 85 / 100;
                        break;
                    }
                    case Normal: break;
                }
                line[x] = qRgba(std::clamp(r, 0, 255), std::clamp(g, 0, 255), std::clamp(b, 0, 255), a);
            }
        }
        return QPixmap::fromImage(img);
    }

    PlateSpec       m_spec;
    QPixmap         m_src;
    mutable QPixmap m_cache[4];
    QSize           m_cacheSize;
};

} // namespace ui
