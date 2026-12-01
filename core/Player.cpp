#include "Player.h"

namespace pg {

bool Player::spendCoins(int c) {
    if (c < 0 || coins_ < c) return false;
    coins_ -= c;
    return true;
}

std::vector<LevelReward> Player::addXp(int xp) {
    std::vector<LevelReward> rewards = LevelSystem::addXp(progress_, xp);
    for (const LevelReward& r : rewards) {       // ap dung phan thuong luon
        coins_ += r.coins;
        if (!r.itemId.empty()) inventory_.add(r.itemId);
    }
    return rewards;
}

bool Player::buyNextSlot() {
    if (!garden_.canUnlockMore()) return false;
    if (!spendCoins(garden_.nextSlotPrice())) return false;
    garden_.unlockNext();
    return true;
}

} // namespace pg
