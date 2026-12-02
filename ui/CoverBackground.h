#pragma once
// Ảnh nền phủ kín widget (cắt phần thừa, không méo) + đổi toạ độ "pixel trong ảnh gốc" sang toạ độ widget.
// Dùng chung cho GameView (màn chơi / nền đăng nhập) và SlotSelectScreen (màn chọn chậu),
// nên mọi thứ đặt theo toạ độ ảnh (chậu, hotspot) luôn khớp với hình dù cửa sổ đổi kích thước.
#include <QColor>
#include <QPainter>
#include <QPixmap>
#include <QPointF>
#include <QRectF>
#include <QSize>
#include <algorithm>

namespace ui {

struct CoverMap {
    double scale = 1.0, ox = 0.0, oy = 0.0;

    CoverMap() = default;
    CoverMap(const QSize& image, const QSize& widget) {
        if (image.isEmpty()) return;
        scale = std::max(double(widget.width()) / image.width(), double(widget.height()) / image.height());
        ox = (widget.width()  - image.width()  * scale) / 2.0;
        oy = (widget.height() - image.height() * scale) / 2.0;
    }
    QPointF toWidget(const QPointF& p) const { return {p.x() * scale + ox, p.y() * scale + oy}; }
    QRectF  toWidget(const QRectF& r) const {
        return {r.x() * scale + ox, r.y() * scale + oy, r.width() * scale, r.height() * scale};
    }
};

class CoverBackground {
public:
    void load(const QString& resourcePath) { m_src = QPixmap(resourcePath); m_cache = QPixmap(); }

    bool  isNull() const    { return m_src.isNull(); }
    QSize imageSize() const { return m_src.size(); }
    CoverMap map(const QSize& widget) const { return CoverMap(m_src.size(), widget); }

    void paint(QPainter& p, const QSize& widget) {
        if (m_src.isNull()) {   // không thấy ảnh: tô màu tạm để không bị đen
            p.fillRect(QRect(QPoint(0, 0), widget), QColor("#d8f0e0"));
            return;
        }
        if (m_cache.isNull() || m_cacheFor != widget) {
            // FastTransformation = nearest-neighbor, giữ pixel sắc nét. Chỉ scale lại khi đổi kích thước.
            const QPixmap scaled = m_src.scaled(widget, Qt::KeepAspectRatioByExpanding, Qt::FastTransformation);
            m_cache = scaled.copy((scaled.width()  - widget.width())  / 2,
                                  (scaled.height() - widget.height()) / 2,
                                  widget.width(), widget.height());
            m_cacheFor = widget;
        }
        p.drawPixmap(0, 0, m_cache);
    }

private:
    QPixmap m_src, m_cache;
    QSize   m_cacheFor;
};

} // namespace ui
