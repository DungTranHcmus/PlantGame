#include "Plant.h"
#include <algorithm>
#include <cmath>
#include <random>

namespace pg {
namespace {

double clampv(double v, double lo, double hi) { return std::max(lo, std::min(hi, v)); }

std::mt19937& pestRng() {
    static std::mt19937 gen{std::random_device{}()};
    return gen;
}

} // namespace

// ============================ Plant ============================

void Plant::advance(Minutes minutes, double rate, bool offline) {
    Minutes left = minutes;
    while (left > 1e-9 && !isWithered()) {
        const Minutes dt = std::min(left, 1.0);   // chia buoc <= 1 phut de cac nguong tinh dung
        step(dt, rate, offline);
        left -= dt;
    }
}

void Plant::step(Minutes dt, double rate, bool offline) {
    const double m = dt * rate;   // phut game thuc su troi qua trong buoc nay

    // --- Nuoc ---
    const double waterBefore = water_;
    water_ -= cfg::kWaterDrainPerMin * m;
    if (offline) water_ = std::max(water_, std::min(waterBefore, cfg::kOfflineWaterFloor));
    water_ = clampv(water_, 0, 100);

    // --- Dinh duong: cham 12 gio dau sau lan bon, sau do tut nhanh ---
    minutesSinceFertilized_ += m;
    const double nutBefore = nutrient_;
    const bool slowPhase = minutesSinceFertilized_ < cfg::kNutrientSlowHours * 60.0;
    nutrient_ -= slowPhase ? cfg::kNutrientSlowPerHour / 60.0 * m
                           : cfg::kNutrientFastPerMin * m;
    if (offline) nutrient_ = std::max(nutrient_, std::min(nutBefore, cfg::kOfflineNutrientFloor));
    nutrient_ = clampv(nutrient_, 0, 100);

    // --- Lich su bon phan (cu nhat o dau deque) ---
    for (double& age : recentFertilizeAges_) age += m;
    while (!recentFertilizeAges_.empty() && recentFertilizeAges_.front() > cfg::kFertilizeWindowMin)
        recentFertilizeAges_.pop_front();

    // --- Sau ---
    if (!pests_.empty()) {
        health_ -= cfg::kPestDamagePerMin * static_cast<double>(pests_.size()) * m;
        if (!offline) {
            minutesSincePestSpawn_ += m;
            if (minutesSincePestSpawn_ >= cfg::kPestRespawnMin) {
                minutesSincePestSpawn_ = 0;
                addPests(1);
            }
        }
    } else {
        minutesSincePestSpawn_ = 0;
    }

    // --- Health: chi thay doi khi online (offline khong lam cay chet vi khat) ---
    if (!offline) {
        const bool lacking = water_ < cfg::kLowWater || nutrient_ < cfg::kLowNutrient;
        if (lacking)
            health_ -= cfg::kHealthLossPerMin * m;
        else if (water_ >= cfg::kOkWater && pests_.empty())
            health_ += cfg::kHealthRegenPerMin * m;
    }
    health_ = clampv(health_, 0, 100);
    if (health_ <= 0) { stage_ = Stage::Withered; return; }

    // --- Lon len (cham 50% neu thieu dinh duong) ---
    if (stage_ != Stage::Mature) {
        const double mult = nutrient_ < cfg::kLowNutrient ? 0.5 : 1.0;
        growthProgress_ = std::min(info_.growMinutes, growthProgress_ + m * mult);
    }

    onStep(m);
    updateStage();
}

void Plant::updateStage() {
    if (stage_ == Stage::Withered) return;
    const double r = growthProgress_ / info_.growMinutes;
    const Stage next = r >= 1.0 ? Stage::Mature
                     : r >= 0.5 ? Stage::Grown
                     : r >= 0.15 ? Stage::Sprout
                                 : Stage::Seed;
    const bool becameMature = (next == Stage::Mature && stage_ != Stage::Mature);
    stage_ = next;
    if (becameMature) onMature();
}

void Plant::waterPlant() {
    if (isWithered()) return;
    water_ = clampv(water_ + cfg::kWaterPerWatering, 0, 100);
}

bool Plant::wouldDieIfFertilized() const {
    return static_cast<int>(recentFertilizeAges_.size()) >= cfg::kFertilizeLimit;
}

void Plant::fertilize() {
    if (isWithered()) return;
    if (wouldDieIfFertilized()) {       // lan thu 4 trong 10 phut
        health_ = 0;
        stage_ = Stage::Withered;
        return;
    }
    nutrient_ = clampv(nutrient_ + cfg::kNutrientPerFertilize, 0, 100);
    minutesSinceFertilized_ = 0;
    recentFertilizeAges_.push_back(0.0);
    if (stage_ != Stage::Mature) {
        growthProgress_ = std::min(info_.growMinutes, growthProgress_ + cfg::kFertilizeSkipMinutes);
        updateStage();
    }
}

bool Plant::removePest(std::size_t index) {
    if (index >= pests_.size()) return false;
    pests_.erase(pests_.begin() + static_cast<std::ptrdiff_t>(index));
    return true;
}

void Plant::addPests(int count) {
    if (isWithered()) return;
    std::uniform_real_distribution<double> dx(0.25, 0.75), dy(0.2, 0.8);
    for (int i = 0; i < count && static_cast<int>(pests_.size()) < cfg::kPestMax; ++i) {
        pests_.push_back(Pest{dx(pestRng()), dy(pestRng())});
        health_ -= cfg::kPestInitialDamage;
    }
    if (health_ <= 0) { health_ = 0; stage_ = Stage::Withered; }
}

int Plant::frameIndex() const {
    const int n = info_.frameCount;
    if (stage_ == Stage::Mature) return n - 1;
    const double r = clampv(growthProgress_ / info_.growMinutes, 0.0, 1.0);
    return std::min(n - 2, static_cast<int>(r * (n - 1)));   // khung cuoi chi dung khi da chin
}

PlantState Plant::state() const {
    PlantState s;
    s.speciesId = info_.id;
    s.water = water_; s.nutrient = nutrient_; s.health = health_;
    s.growthProgress = growthProgress_;
    s.stage = stage_;
    s.pests = pests_;
    s.minutesSinceFertilized = minutesSinceFertilized_;
    s.recentFertilizeAges.assign(recentFertilizeAges_.begin(), recentFertilizeAges_.end());
    s.minutesSincePestSpawn = minutesSincePestSpawn_;
    s.auxTimer = auxTimer_;
    s.auxFlag = auxFlag_;
    return s;
}

void Plant::setState(const PlantState& s) {
    water_ = s.water; nutrient_ = s.nutrient; health_ = s.health;
    growthProgress_ = s.growthProgress;
    stage_ = s.stage;
    pests_ = s.pests;
    minutesSinceFertilized_ = s.minutesSinceFertilized;
    recentFertilizeAges_.assign(s.recentFertilizeAges.begin(), s.recentFertilizeAges.end());
    minutesSincePestSpawn_ = s.minutesSincePestSpawn;
    auxTimer_ = s.auxTimer;
    auxFlag_ = s.auxFlag;
}

// ============================ Crop ============================

HarvestResult Crop::harvest() {
    HarvestResult r;
    if (!isMature()) return r;
    r.success = true;
    r.coins = priceNow(info_.basePrice);   // gia x he so health
    r.xp = info_.harvestXp;
    r.slotFreed = true;                    // thu 1 lan, slot tro lai trong
    return r;
}

// ========================== FruitTree ==========================

void FruitTree::onStep(Minutes dt) {
    if (isMature() && !auxFlag_) {
        auxTimer_ += dt;
        if (auxTimer_ >= info_.regrowMinutes) { auxFlag_ = true; auxTimer_ = 0; }
    }
}

int FruitTree::frameIndex() const {
    if (isMature() && !auxFlag_) return info_.postHarvestFrame;   // da hai, chua moc lai
    return Plant::frameIndex();
}

HarvestResult FruitTree::harvest() {
    HarvestResult r;
    if (!isMature() || !auxFlag_) return r;
    r.success = true;
    r.coins = priceNow(info_.basePrice);
    r.xp = info_.harvestXp;
    r.slotFreed = false;                   // cay van o lai
    auxFlag_ = false;
    auxTimer_ = 0;
    return r;
}

// ======================= OrnamentalPlant =======================

void OrnamentalPlant::onStep(Minutes dt) {
    if (isMature()) auxTimer_ += dt;       // tich XP thu dong
}

HarvestResult OrnamentalPlant::harvest() {
    HarvestResult r;
    if (!isMature() || info_.xpPerHour <= 0) return r;
    const int xp = static_cast<int>(auxTimer_ / 60.0 * info_.xpPerHour);
    auxTimer_ -= xp * 60.0 / info_.xpPerHour;
    r.success = true;
    r.xp = xp;
    return r;
}

} // namespace pg
