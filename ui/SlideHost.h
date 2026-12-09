#pragma once
#include <QEasingCurve>
#include <QEvent>
#include <QPoint>
#include <QPropertyAnimation>
#include <QResizeEvent>
#include <QSizePolicy>
#include <QWidget>
#include <algorithm>

namespace ui {

// Khung chứa thẻ Notification: thẻ con trượt ngang (từ trái vào / ra trái) trong vùng cắt của khung này,
// còn khung giữ nguyên chỗ trong layout nên các thẻ khác không bị giật.
class SlideHost : public QWidget {
public:
    explicit SlideHost(QWidget* card, QWidget* parent = nullptr) : QWidget(parent), m_card(card) {
        card->setParent(this);
        card->move(0, 0);
        m_anim = new QPropertyAnimation(card, "pos", this);
        QObject::connect(m_anim, &QPropertyAnimation::finished, this, [this] { if (!m_open) hide(); });
        setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    }
    void slideIn() {
        if (m_open && isVisible()) return;
        const bool wasShown = !isHidden();               // đang trượt ra dở thì quay lại từ vị trí hiện tại
        const QPoint start = wasShown ? m_card->pos()
                                      : QPoint(-std::max(width(), m_card->sizeHint().width()), 0);
        m_open = true;
        m_anim->stop();
        show();
        updateGeometry();
        m_card->move(start);
        m_anim->setDuration(380);
        m_anim->setEasingCurve(QEasingCurve::OutCubic);
        m_anim->setStartValue(start);
        m_anim->setEndValue(QPoint(0, 0));
        m_anim->start();
    }
    void slideOut() {
        if (!m_open) return;
        m_open = false;
        m_anim->stop();
        m_anim->setDuration(260);
        m_anim->setEasingCurve(QEasingCurve::InCubic);
        m_anim->setStartValue(m_card->pos());
        m_anim->setEndValue(QPoint(-width() - 8, 0));
        m_anim->start();
    }
    void refit() { updateGeometry(); }
    QSize sizeHint() const override {
        // Thẻ có bề rộng cố định (đã scale): phải tôn trọng min/max của thẻ, vì sizeHint của layout bên trong
        // chỉ theo độ dài chữ (vd. "Take care of your plants!") và sẽ làm khung hẹp lại, cắt thẻ.
        const int w = std::clamp(m_card->sizeHint().width(), m_card->minimumWidth(), m_card->maximumWidth());
        int h = m_card->hasHeightForWidth() ? m_card->heightForWidth(w) : m_card->sizeHint().height();
        h = std::clamp(std::max(h, m_card->minimumSizeHint().height()), m_card->minimumHeight(), m_card->maximumHeight());
        return {w, h};
    }
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void resizeEvent(QResizeEvent* e) override {
        QWidget::resizeEvent(e);
        m_card->setGeometry(m_card->x(), 0, width(), height());
    }
    bool event(QEvent* e) override {
        // Thẻ con đổi cỡ (chữ dài, scale HUD) hoặc khung vừa hiện ra: tính lại cỡ. Lưu ý: khi HUD đang ẩn
        // (màn đăng nhập) Qt không gửi LayoutRequest, nên showEvent cũng phải báo lại.
        if (e->type() == QEvent::LayoutRequest || e->type() == QEvent::Show) updateGeometry();
        return QWidget::event(e);
    }

private:
    QWidget*            m_card;
    QPropertyAnimation* m_anim = nullptr;
    bool                m_open = true;
};

} // namespace ui
