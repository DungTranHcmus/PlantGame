#pragma once
// Lop phu "Paused" (cung kieu the giua man hinh nhu Log in): Resume, Settings,
// 2 thanh am luong Music / Sound (tuong trung, chua co audio that), Log out, Exit.
// Chi lo giao dien va phat tin hieu; MainWindow quyet dinh tam dung game, dang xuat, thoat.
#include <QMouseEvent>
#include <QWidget>

class QLabel;
class QSlider;
class QStackedWidget;

namespace ui {

class PixelButton;

class PauseOverlay : public QWidget {
    Q_OBJECT
public:
    explicit PauseOverlay(QWidget* parent = nullptr);

    void open(bool fullscreen);          // ve trang chinh, dong bo nut Fullscreen; goi truoc show()
    int musicVolume() const;             // 0..100
    int soundVolume() const;             // 0..100

signals:
    void resumeRequested();
    void logoutRequested();
    void exitRequested();
    void musicVolumeChanged(int percent);    // noi vao audio khi co
    void soundVolumeChanged(int percent);
    void fullscreenToggled(bool on);

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override { e->accept(); }   // chan click xuong man hinh duoi
    void keyPressEvent(QKeyEvent* e) override;                       // Esc: ve trang chinh / tiep tuc

private:
    QWidget* buildMainPage();
    QWidget* buildSettingsPage();
    QWidget* volumeRow(const QString& name, int initial, QSlider*& slider);
    void updateFullscreenText();

    QStackedWidget* m_pages = nullptr;   // 0 = Paused, 1 = Settings
    QSlider* m_music = nullptr;
    QSlider* m_sound = nullptr;
    PixelButton* m_fullBtn = nullptr;
    bool m_fullscreen = false;
};

} // namespace ui
