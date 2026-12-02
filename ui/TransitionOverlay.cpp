#include "TransitionOverlay.h"
#include "PixelTheme.h"
#include <QEasingCurve>
#include <QEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>

namespace ui {

TransitionOverlay::TransitionOverlay(QWidget* parent) : QWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);
    m_anim.setStartValue(0.0);
    m_anim.setEndValue(1.0);
    m_anim.setEasingCurve(QEasingCurve::InOutQuad);

    connect(&m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
        m_t = v.toDouble();
        update();
    });
    connect(&m_anim, &QVariantAnimation::finished, this, &TransitionOverlay::onAnimationFinished);

    m_holdTimer.setSingleShot(true);
    connect(&m_holdTimer, &QTimer::timeout, this, [this] {
        if (m_whileCovered) m_whileCovered();    // đổi cảnh ngay lúc màn đen kín
        emit covered();
        startPhase(Phase::Revealing, revealMs);
    });

    if (parent) {
        parent->installEventFilter(this);        // theo dõi để luôn phủ kín parent
        setGeometry(parent->rect());
    }
    hide();
}

void TransitionOverlay::play(std::function<void()> whileCovered, std::function<void()> onFinished) {
    if (isRunning()) return;
    m_whileCovered = std::move(whileCovered);
    m_onFinished = std::move(onFinished);
    setGeometry(parentWidget()->rect());
    raise();
    show();
    setFocus();                                  // nuốt phím trong lúc chuyển cảnh
    startPhase(Phase::Covering, coverMs);
}

void TransitionOverlay::startPhase(Phase phase, int durationMs) {
    m_phase = phase;
    m_t = 0.0;
    m_anim.stop();
    m_anim.setDuration(qMax(1, durationMs));
    m_anim.start();
    update();
}

void TransitionOverlay::onAnimationFinished() {
    if (m_phase == Phase::Covering) {
        m_phase = Phase::Holding;
        m_t = 1.0;
        update();
        m_holdTimer.start(holdMs);
    } else if (m_phase == Phase::Revealing) {
        m_phase = Phase::Idle;
        hide();
        if (m_onFinished) m_onFinished();
        emit finished();
    }
}

void TransitionOverlay::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, false);
    const int w = width(), h = height();
    constexpr int kEdge = 6;                     // vạch sáng ở mép đang chạy, như thanh loading
    const QColor edge = theme::kPanelFill;

    switch (m_phase) {
    case Phase::Covering: {                      // đen phủ dần từ mép trái sang phải
        const int x = qRound(w * m_t);
        p.fillRect(QRect(0, 0, x, h), Qt::black);
        if (x > 0 && x < w) p.fillRect(QRect(x - kEdge, 0, kEdge, h), edge);
        break;
    }
    case Phase::Holding: {
        p.fillRect(rect(), Qt::black);
        p.setPen(theme::kPanelFill);
        p.setFont(theme::font(20, true));
        p.drawText(rect(), Qt::AlignCenter, QStringLiteral("Loading..."));
        break;
    }
    case Phase::Revealing: {                     // mép trái đen lùi sang phải: cảnh mới lộ ra từ trái
        const int x = qRound(w * m_t);
        p.fillRect(QRect(x, 0, w - x, h), Qt::black);
        if (x > 0 && x < w) p.fillRect(QRect(x, 0, kEdge, h), edge);
        break;
    }
    case Phase::Idle:
        break;
    }
}

bool TransitionOverlay::eventFilter(QObject* watched, QEvent* e) {
    if (watched == parentWidget() && e->type() == QEvent::Resize)
        setGeometry(parentWidget()->rect());
    return QWidget::eventFilter(watched, e);
}

void TransitionOverlay::mousePressEvent(QMouseEvent* e)       { e->accept(); }
void TransitionOverlay::mouseReleaseEvent(QMouseEvent* e)     { e->accept(); }
void TransitionOverlay::mouseDoubleClickEvent(QMouseEvent* e) { e->accept(); }
void TransitionOverlay::keyPressEvent(QKeyEvent* e)           { e->accept(); }

} // namespace ui
