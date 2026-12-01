#include "LevelSystem.h"

namespace pg {

std::string LevelSystem::itemForLevel(int level) {
    return (level > 0 && level % 5 == 0) ? "fertilizer" : "";   // moi 5 level tang 1 vat pham
}

std::vector<LevelReward> LevelSystem::addXp(Progress& p, int xp) {
    std::vector<LevelReward> rewards;
    if (p.level >= cfg::kMaxLevel) return rewards;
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
