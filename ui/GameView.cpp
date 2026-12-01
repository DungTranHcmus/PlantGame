#include "GameView.h"
#include <QPainter>

GameView::GameView(QWidget* parent)
    : QWidget(parent), m_background(":/assets/ui/background.png") {
    setMinimumSize(480, 270);
}

void GameView::paintEvent(QPaintEvent*) {
    QPainter p(this);

    // Không tìm thấy ảnh: tô màu nền tạm để không bị trống/đen
    if (m_background.isNull()) {
        p.fillRect(rect(), QColor("#d8f0e0"));
        return;
    }

    // Phóng to ảnh phủ kín widget (cắt phần thừa ở rìa, không méo tỉ lệ).
    // FastTransformation = nearest-neighbor, giữ pixel sắc nét.
    QPixmap scaled = m_background.scaled(size(), Qt::KeepAspectRatioByExpanding,
                                         Qt::FastTransformation);
    p.drawPixmap((width() - scaled.width()) / 2,
                 (height() - scaled.height()) / 2, scaled);
}
