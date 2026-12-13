#include "ui/CameraOverlay.h"
#include <QFont>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <algorithm>
#include "ui/PixelTheme.h"
#include "ui/PixelWidgets.h"
#include "ui/UiScale.h"

namespace ui {
namespace {
const char* kIconFile = ":/assets/ui/icons/ui_camera.png";      // icon gửi sau: có file thì tự dùng, chưa có thì hiện chữ
}

CameraOverlay::CameraOverlay(QWidget* parent) : QWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);                              // để nhận phím Esc

    const QPixmap icon(kIconFile);
    if (icon.isNull()) {
        m_shutter = new PixelButton(QStringLiteral("Camera"), PixelButton::Style::Primary, this);   // tạm: chữ thay icon
    } else {
        m_shutter = new PixelButton(PixelButton::Style::Icon, this);
        m_shutter->setPixmap(icon);
    }
    m_shutter->setToolTip(QStringLiteral("Take photo"));
    connect(m_shutter, &QAbstractButton::clicked, this, &CameraOverlay::shutterClicked);
}

void CameraOverlay::layoutShutter() {
    const double s = uiScaleFor(width(), height());
    const bool iconMode = m_shutter->sizeHint().width() <= 64;     // Style::Icon là ô vuông
    const int w = iconMode ? scaled(64, s) : scaled(150, s);
    const int h = iconMode ? scaled(64, s) : scaled(50, s);
    m_shutter->setFixedSize(w, h);
    m_shutter->move((width() - w) / 2, height() - h - std::max(14, height() / 28));   // giữa, sát đáy
}

void CameraOverlay::resizeEvent(QResizeEvent* e) {
    QWidget::resizeEvent(e);
    layoutShutter();
}

void CameraOverlay::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    if (!m_frame.isNull()) p.drawPixmap(rect(), m_frame);          // phủ kín HUD bằng khung hình sạch
    else p.fillRect(rect(), Qt::black);

    // --- 4 góc khung ngắm: tỉ lệ theo chiều cao (đo trên ảnh mẫu: lề ~4.5%, cánh dài ~20%, dày ~4%) ---
    const double h = height();
    const double margin = h * 0.045, arm = h * 0.20, th = h * 0.04;
    const double L = margin, T = margin, R = width() - margin, B = height() - margin;
    QPainterPath brackets;
    brackets.setFillRule(Qt::WindingFill);                         // chỗ 2 cánh giao nhau chỉ tô 1 lần (không đậm hơn)
    brackets.addRect(L, T, arm, th);            brackets.addRect(L, T, th, arm);               // trên-trái
    brackets.addRect(R - arm, T, arm, th);      brackets.addRect(R - th, T, th, arm);          // trên-phải
    brackets.addRect(L, B - th, arm, th);       brackets.addRect(L, B - arm, th, arm);         // dưới-trái
    brackets.addRect(R - arm, B - th, arm, th); brackets.addRect(R - th, B - arm, th, arm);    // dưới-phải
    p.fillPath(brackets, QColor(255, 255, 255, 105));

    // --- vòng tròn ngắm ở chính giữa màn hình (đo trên ảnh mẫu: bán kính ~10% chiều cao, nét ~1.3%) ---
    const QColor ringColor(255, 255, 255, 105);                   // cùng độ mờ với 4 góc cho đồng bộ
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(ringColor, std::max(3.0, h * 0.013)));
    p.drawEllipse(QPointF(width() / 2.0, height() / 2.0), h * 0.10, h * 0.10);
    p.setPen(Qt::NoPen);

    // --- dòng gợi ý ngay trên nút chụp ---
    QFont f = theme::font(std::max(11, static_cast<int>(h * 0.022)), true);
    p.setFont(f);
    const QRect hint(0, m_shutter->y() - static_cast<int>(h * 0.05), width(), static_cast<int>(h * 0.04));
    const QString text = tr("Press the camera button to take a photo  -  Esc to cancel");
    p.setPen(QColor(0, 0, 0, 150));
    p.drawText(hint.translated(1, 1), Qt::AlignCenter, text);
    p.setPen(Qt::white);
    p.drawText(hint, Qt::AlignCenter, text);
}

void CameraOverlay::keyPressEvent(QKeyEvent* e) {
    if (e->key() == Qt::Key_Escape) emit cancelRequested();
    else QWidget::keyPressEvent(e);
}

void CameraOverlay::mousePressEvent(QMouseEvent* e) {
    if (e->button() == Qt::RightButton) emit cancelRequested();    // chuột trái bấm ra ngoài nút: bỏ qua (chặn click xuống chậu/cây)
    e->accept();
}

void CameraOverlay::hideEvent(QHideEvent* e) {
    QWidget::hideEvent(e);
    m_frame = QPixmap();                                           // giải phóng ảnh khi thoát
}

} // namespace ui
