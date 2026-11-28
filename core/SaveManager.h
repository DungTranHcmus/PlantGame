#pragma once
#include <string>
#include "Player.h"

namespace pg {

// Luu/doc Player ra JSON (cai dat bang nlohmann/json trong .cpp, header khong lo ra ngoai).
class SaveManager {
public:
    static bool save(const Player& player, const std::string& path);
    static bool load(Player& player, const std::string& path);
};

} // namespace pg
