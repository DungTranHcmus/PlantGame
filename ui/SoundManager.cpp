// ui/SoundManager.cpp
#include "SoundManager.h"
#include <QAudio>
#include <QSoundEffect>
#include <QUrl>

namespace ui {

SoundManager& SoundManager::instance() {
    static SoundManager s;
    return s;
}

SoundManager::SoundManager(QObject* parent) : QObject(parent) {
    struct Row { Sfx id; const char* file; };
    static const Row table[] = {
        {Sfx::Click, "click"},     {Sfx::Water, "water"},   {Sfx::Fertilize, "fertilize"},
        {Sfx::Plant, "plant"},     {Sfx::Harvest, "harvest"}, {Sfx::Coin, "coin"},
        {Sfx::LevelUp, "levelUp"}, {Sfx::Error, "error"},   {Sfx::Pest, "pest"},
        {Sfx::Ready, "ready"},     {Sfx::Noti, "noti"},
        {Sfx::Achievement, "achievement"},
    };
    for (const Row& r : table) {
        auto* fx = new QSoundEffect(this);
        fx->setSource(QUrl(QStringLiteral("qrc:/assets/sfx/%1.wav").arg(QLatin1String(r.file))));
        fx->setVolume(m_volume);
        m_fx.insert(int(r.id), fx);
    }
}

void SoundManager::play(Sfx s) {
    QSoundEffect* fx = m_fx.value(int(s), nullptr);
    if (fx && fx->status() == QSoundEffect::Ready) fx->play();
}

void SoundManager::setVolumePercent(int percent) {
    m_volume = QAudio::convertVolume(percent / 100.0f, QAudio::LogarithmicVolumeScale,
                                     QAudio::LinearVolumeScale);       // cùng thang với nhạc nền
    for (QSoundEffect* fx : m_fx) fx->setVolume(m_volume);
}

} // namespace ui