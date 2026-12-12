// ui/SoundManager.h
#pragma once
#include <QHash>
#include <QObject>

class QSoundEffect;

namespace ui {

enum class Sfx { Click, Water, Fertilize, Plant, Harvest, Coin, LevelUp, Error, Pest, Ready, Noti, Achievement };

class SoundManager : public QObject {
    Q_OBJECT
public:
    static SoundManager& instance();
    void play(Sfx s);                         // thiếu file => im lặng, không lỗi

public slots:
    void setVolumePercent(int percent);       // 0..100, nối với thanh Sound

private:
    explicit SoundManager(QObject* parent = nullptr);
    QHash<int, QSoundEffect*> m_fx;
    float m_volume = 0.5f;
};

} // namespace ui