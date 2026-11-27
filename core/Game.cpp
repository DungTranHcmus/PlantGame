#include "Game.h"
#include <algorithm>
#include <fstream>

void Game::waterPlant() {
    m_water = std::min(100, m_water + 20);
    m_coins += 1;  // tạm thời, để thấy dữ liệu thay đổi và được lưu
}

void Game::tick() {
    m_water = std::max(0, m_water - 1);
}

bool Game::save(const std::string& path) const {
    std::ofstream f(path);
    if (!f) return false;
    f << m_coins << ' ' << m_water << '\n';
    return true;
}

bool Game::load(const std::string& path) {
    std::ifstream f(path);
    if (!f) return false;
    f >> m_coins >> m_water;
    return true;
}