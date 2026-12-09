#include "MusicPlayer.h"
#include <QAudio>
#include <QAudioOutput>
#include <QMediaPlayer>
#include <QUrl>

namespace ui {

MusicPlayer::MusicPlayer(const QStringList& playlist, QObject* parent)
    : QObject(parent), m_playlist(playlist) {
    m_audio = new QAudioOutput(this);
    m_audio->setVolume(0.4f);                  // giá trị ban đầu; MainWindow đồng bộ với thanh Music ngay sau đó
    m_player = new QMediaPlayer(this);
    m_player->setAudioOutput(m_audio);
    connect(m_player, &QMediaPlayer::mediaStatusChanged, this, [this](QMediaPlayer::MediaStatus st) {
        if (st == QMediaPlayer::EndOfMedia) playTrack(m_track + 1);    // hết bài -> qua bài kế
    });
}

void MusicPlayer::start() { playTrack(0); }

void MusicPlayer::playTrack(int index) {
    if (m_playlist.isEmpty()) return;
    m_track = index % static_cast<int>(m_playlist.size());
    m_player->setSource(QUrl(m_playlist[m_track]));
    m_player->play();
}

void MusicPlayer::setVolumePercent(int percent) {
    m_audio->setVolume(QAudio::convertVolume(percent / 100.0f,
                                             QAudio::LogarithmicVolumeScale,
                                             QAudio::LinearVolumeScale));
}

} // namespace ui
