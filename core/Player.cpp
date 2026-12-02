#include "Player.h"
#include "PlantFactory.h"

namespace pg {

Player::Player(std::string username) : username_(std::move(username)) {
    inventory_.add("pot_default");
    inventory_.add("bg_default");
}

bool Player::spendCoins(int c) {
    if (c < 0 || coins_ < c) return false;
    coins_ -= c;
    return true;
}

std::vector<LevelReward> Player::addXp(int xp) {
    std::vector<LevelReward> rewards = LevelSystem::addXp(progress_, xp);
    for (const LevelReward& r : rewards) {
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

bool Player::plantSeed(int slot, const std::string& speciesId) {
    if (!validSlot(slot) || !garden_.slot(slot).empty()) return false;
    const std::string seedId = "seed_" + speciesId;
    if (!inventory_.has(seedId)) return false;
    std::unique_ptr<Plant> plant = PlantFactory::create(speciesId);
    if (!plant) return false;
    inventory_.remove(seedId);
    garden_.slot(slot).plantSeed(std::move(plant));
    return true;
}

bool Player::waterSlot(int slot) {
    if (!validSlot(slot)) return false;
    Plant* p = garden_.slot(slot).plant();
    if (!p || p->isWithered()) return false;
    const bool wasThirsty = p->water() < 80.0;
    p->waterPlant();
    if (wasThirsty) addXp(1);          // tuoi khi nuoc day thi khong duoc XP
    return true;
}

bool Player::useFertilizer(int slot) {
    if (!validSlot(slot)) return false;
    Plant* p = garden_.slot(slot).plant();
    if (!p || p->isWithered() || !inventory_.has("fertilizer")) return false;
    inventory_.remove("fertilizer");
    p->fertilize();                    // UI nen goi wouldDieIfFertilized() de canh bao truoc
    return true;
}

bool Player::removePest(int slot, std::size_t pestIndex) {
    if (!validSlot(slot)) return false;
    Plant* p = garden_.slot(slot).plant();
    if (!p || !p->removePest(pestIndex)) return false;
    addXp(cfg::kPestRemoveXp);
    return true;
}

HarvestResult Player::harvest(int slot) {
    if (!validSlot(slot)) return {};
    GardenSlot& s = garden_.slot(slot);
    if (s.empty()) return {};
    const HarvestResult r = s.plant()->harvest();   // da hinh: moi loai tu quyet dinh
    if (!r.success) return r;
    coins_ += r.coins;
    addXp(r.xp);
    if (r.slotFreed) s.clear();
    return r;
}

bool Player::shovel(int slot) {
    if (!validSlot(slot) || garden_.slot(slot).empty()) return false;
    garden_.slot(slot).clear();
    return true;
}

bool Player::equipPot(int slot, const std::string& potId) {
    if (!validSlot(slot) || !inventory_.has(potId)) return false;
    garden_.slot(slot).setPotSkin(potId);
    return true;
}

bool Player::equipDecor(int slot, const std::string& decorId) {
    if (!validSlot(slot)) return false;
    if (!decorId.empty() && !inventory_.has(decorId)) return false;
    garden_.slot(slot).setDecor(decorId);
    return true;
}

bool Player::equipBackground(const std::string& bgId) {
    if (!inventory_.has(bgId)) return false;
    backgroundId_ = bgId;
    return true;
}

} // namespace pg
