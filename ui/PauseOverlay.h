#pragma once
// Lop phu "Paused" (cung kieu the giua man hinh nhu Log in): Resume,
// 2 thanh am luong Music / Sound, Log out, Exit.
// Chi lo giao dien va phat tin hieu; MainWindow quyet dinh tam dung game, dang xuat, thoat.
#include <QMouseEvent>
#include <QWidget>

class QLabel;
class QSlider;

namespace ui {

class PixelButton;

class PauseOverlay : public QWidget {
    Q_OBJECT
public:
    explicit PauseOverlay(QWidget* parent = nullptr);

    int musicVolume() const;             // 0..100
    int soundVolume() const;             // 0..100

signals:
    void resumeRequested();
    void logoutRequested();
    void exitRequested();
    void musicVolumeChanged(int percent);    // noi vao audio khi co
    void soundVolumeChanged(int percent);

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override { e->accept(); }   // chan click xuong man hinh duoi
    void keyPressEvent(QKeyEvent* e) override;                       // Esc: tiep tuc

private:
    QWidget* buildMainPage();
    QWidget* volumeRow(const QString& name, int initial, QSlider*& slider);

    QSlider* m_music = nullptr;
    QSlider* m_sound = nullptr;
};

} // namespace ui
