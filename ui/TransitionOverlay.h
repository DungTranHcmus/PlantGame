#pragma once
// Chuyển cảnh: màn đen quét từ TRÁI sang PHẢI che kín màn hình, giữ một nhịp ("Loading..."),
// rồi đường đen lùi dần theo hướng trái -> phải để lộ cảnh mới.
// Việc đổi cảnh thật sự làm trong callback `whileCovered` (lúc màn đã đen hoàn toàn).
#include <QTimer>
#include <QVariantAnimation>
#include <QWidget>
#include <functional>

namespace ui {

class TransitionOverlay : public QWidget {
    Q_OBJECT
public:
    // parent = widget chứa các cảnh; overlay tự phủ kín parent và luôn nằm trên cùng khi chạy
    explicit TransitionOverlay(QWidget* parent);

    bool isRunning() const { return m_phase != Phase::Idle; }

    // Đang chạy thì bỏ qua lệnh mới (tránh bấm đúp). whileCovered chạy đúng 1 lần giữa hai nửa hiệu ứng.
    void play(std::function<void()> whileCovered, std::function<void()> onFinished = {});

    int coverMs = 450;    // thời gian quét che
    int holdMs = 250;     // thời gian giữ màn đen
    int revealMs = 450;   // thời gian mở ra

signals:
    void covered();       // phát khi màn đã đen hoàn toàn (sau whileCovered)
    void finished();

protected:
    void paintEvent(QPaintEvent*) override;
    bool eventFilter(QObject* watched, QEvent* e) override;
    // Chặn chuột/phím xuống cảnh bên dưới trong lúc chuyển cảnh
    void mousePressEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void mouseDoubleClickEvent(QMouseEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;

private:
    enum class Phase { Idle, Covering, Holding, Revealing };

    void startPhase(Phase phase, int durationMs);
    void onAnimationFinished();

    Phase m_phase = Phase::Idle;
    double m_t = 0.0;                 // tiến độ 0..1 của pha hiện tại
    QVariantAnimation m_anim;
    QTimer m_holdTimer;
    std::function<void()> m_whileCovered, m_onFinished;
};

} // namespace ui
