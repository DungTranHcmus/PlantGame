#include "LevelSystem.h"

namespace pg {

std::string LevelSystem::itemForLevel(int level) {
    if (level % 5 != 0) return "";
    return level % 10 == 0 ? "seed_pumpkin" : "fertilizer";
}

std::vector<LevelReward> LevelSystem::addXp(Progress& p, int xp) {
    std::vector<LevelReward> rewards;
    if (xp <= 0 || p.level >= cfg::kMaxLevel) return rewards;
    p.xp += xp;
    while (p.level < cfg::kMaxLevel && p.xp >= xpForNext(p.level)) {
        p.xp -= xpForNext(p.level);
        ++p.level;
        rewards.push_back({p.level, coinsForLevel(p.level), itemForLevel(p.level)});
    }
    if (p.level >= cfg::kMaxLevel) p.xp = 0;
    return rewards;
}

} // namespace pg
