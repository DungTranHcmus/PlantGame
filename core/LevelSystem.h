#pragma once
#include <string>
#include <vector>
#include "Config.h"

namespace pg {

struct Progress { int level = 1; int xp = 0; };

struct LevelReward {
    int         level = 0;
    int         coins = 0;
    std::string itemId;   // rong neu khong co vat pham
};

// Cong thuc thay cho bang 100 dong:
//   xp de len level L+1  = 30 + 5*L
//   thuong coins         = 10*L
//   moi 5 level          = tang them 1 vat pham (itemForLevel)
class LevelSystem {
public:
    static int         xpForNext(int level) { return 30 + 5 * level; }
    static int         coinsForLevel(int level) { return 10 * level; }
    static std::string itemForLevel(int level);   // "" neu khong co

    // Cong XP, tra ve danh sach phan thuong cua cac level vua dat duoc
    static std::vector<LevelReward> addXp(Progress& p, int xp);
};

} // namespace pg
