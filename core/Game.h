#pragma once
#include <string>

class Game {
public:
    int coins() const { return m_coins; }
    int water() const { return m_water; }

    void waterPlant();   // tưới cây
    void tick();         // gọi mỗi giây: nước giảm dần
    bool save(const std::string& path) const;
    bool load(const std::string& path);

private:
    int m_coins = 100;
    int m_water = 50;    // 0..100
};