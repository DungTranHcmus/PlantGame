#pragma once
// Nhạc nền: phát lần lượt các bài trong playlist, hết bài cuối thì quay lại bài đầu.
// Tách khỏi MainWindow: MainWindow chỉ gọi start() và nối thanh Music của màn Pause vào setVolumePercent().
#include <QObject>
#include <QStringList>

class QAudioOutput;
class QMediaPlayer;

namespace ui {

class MusicPlayer : public QObject {
    Q_OBJECT
public:
    // playlist: danh sách URL (vd "qrc:/assets/music/bgm1.mp3")
    explicit MusicPlayer(const QStringList& playlist, QObject* parent = nullptr);

    void start();                              // phát bài đầu tiên

public slots:
    void setVolumePercent(int percent);        // 0..100 (thang log cho cảm giác to/nhỏ đều tay)

private:
    void playTrack(int index);

    QMediaPlayer* m_player = nullptr;
    QAudioOutput* m_audio = nullptr;
    QStringList   m_playlist;
    int           m_track = 0;
};

} // namespace ui
