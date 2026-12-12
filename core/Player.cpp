#include "Player.h"
#include <algorithm>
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
    pendingRewards_.insert(pendingRewards_.end(), rewards.begin(), rewards.end());
    return rewards;
}

bool Player::claimQuest(int index, QuestReward& out) {
    QuestReward r;
    if (!quests_.claim(index, r)) return false;
    coins_ += r.coins;                               // khong tinh vao nhiem vu EarnCoins (chi tinh coins tu thu hoach)
    addXp(r.xp);
    out = r;
    return true;
}

// ---- Thanh tich ----
int Player::achievementProgress(int index) const {
    const auto& defs = achievementDefs();
    if (index < 0 || index >= static_cast<int>(defs.size())) return 0;
    const AchievementDef& d = defs[static_cast<std::size_t>(index)];
    return std::clamp(d.value(*this), 0, d.target);
}

bool Player::achievementDone(int index) const {
    const auto& defs = achievementDefs();
    if (index < 0 || index >= static_cast<int>(defs.size())) return false;
    return achievementProgress(index) >= defs[static_cast<std::size_t>(index)].target;
}

bool Player::achievementClaimed(int index) const {
    const auto& defs = achievementDefs();
    if (index < 0 || index >= static_cast<int>(defs.size())) return false;
    return achievements_.get(defs[static_cast<std::size_t>(index)].id).claimed;
}

int Player::claimableAchievements() const {
    int n = 0;
    for (int i = 0; i < static_cast<int>(achievementDefs().size()); ++i)
        if (achievementClaimable(i)) ++n;
    return n;
}

std::vector<int> Player::takeNewAchievements() {
    std::vector<int> fresh;
    const auto& defs = achievementDefs();
    for (int i = 0; i < static_cast<int>(defs.size()); ++i) {
        const char* id = defs[static_cast<std::size_t>(i)].id;
        if (!achievementDone(i) || achievements_.get(id).announced) continue;
        achievements_.markAnnounced(id);
        fresh.push_back(i);
    }
    return fresh;
}

bool Player::claimAchievement(int index, QuestReward& out) {
    if (!achievementClaimable(index)) return false;
    const AchievementDef& d = achievementDefs()[static_cast<std::size_t>(index)];
    achievements_.markClaimed(d.id);
    coins_ += d.rewardCoins;                         // giong nhiem vu: khong tinh vao nhiem vu EarnCoins
    addXp(d.rewardXp);
    out.coins = d.rewardCoins;
    out.xp = d.rewardXp;
    return true;
}

Timestamp Player::secondsUntilHunt(Timestamp now) const {
    const Timestamp left = huntReadyAt_ - now;
    // chan dong ho may bi chinh lui: khong bao gio phai cho qua mot chu ky cooldown
    return std::clamp<Timestamp>(left, 0, static_cast<Timestamp>(cfg::kHuntCooldownSec));
}

std::vector<LevelReward> Player::claimHunt(const HuntResult& r, Timestamp now) {
    coins_ += r.coins;
    bugsCaught_ += r.caught;
    huntReadyAt_ = now + static_cast<Timestamp>(cfg::kHuntCooldownSec);
    return addXp(r.xp);                              // addXp cung ghi vao pendingRewards_ (xem takeRewards)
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
    quests_.record(QuestType::Plant);
    collection_.recordPlanted(speciesId);
    return true;
}

bool Player::waterSlot(int slot) {
    if (!validSlot(slot)) return false;
    Plant* p = garden_.slot(slot).plant();
    if (!p || p->isWithered()) return false;
    const bool wasThirsty = p->water() < 80.0;
    p->waterPlant();
    if (wasThirsty) {                  // tuoi khi nuoc day thi khong duoc XP, cung khong tinh nhiem vu (chong cay luot)
        addXp(1);
        quests_.record(QuestType::Water);
    }
    return true;
}

bool Player::useFertilizer(int slot) {
    if (!validSlot(slot)) return false;
    Plant* p = garden_.slot(slot).plant();
    if (!p || p->isWithered() || !inventory_.has("fertilizer")) return false;
    inventory_.remove("fertilizer");
    p->fertilize();                    // UI nen goi wouldDieIfFertilized() de canh bao truoc
    quests_.record(QuestType::Fertilize);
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
    const std::string speciesId = s.plant()->species().id;   // lay truoc: hoa thu xong thi slot bi don
    const HarvestResult r = s.plant()->harvest();   // da hinh: moi loai tu quyet dinh
    if (!r.success) return r;
    collection_.recordHarvested(speciesId);
    coins_ += r.coins;
    addXp(r.xp);
    quests_.record(QuestType::Harvest);
    quests_.record(QuestType::EarnCoins, r.coins);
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

bool Player::equipBackground(const std::string& bgId) {
    if (!inventory_.has(bgId)) return false;
    backgroundId_ = bgId;
    return true;
}

} // namespace pg
