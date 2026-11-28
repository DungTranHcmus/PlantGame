#pragma once
#include <deque>
#include <memory>
#include <string>
#include <vector>
#include "Common.h"
#include "Config.h"
#include "Pest.h"
#include "Species.h"

namespace pg {

// Anh chup trang thai de SaveManager luu/doc ma khong phai biet noi bo cua Plant.
struct PlantState {
    std::string        speciesId;
    double             water = 60, nutrient = 60, health = 100;
    double             growthProgress = 0;          // phut da lon
    Stage              stage = Stage::Seed;
    std::vector<Pest>  pests;
    double             minutesSinceFertilized = 0;
    std::vector<double> recentFertilizeAges;        // "tuoi" (phut) cua cac lan bon gan day
    double             minutesSincePestSpawn = 0;
    double             auxTimer = 0;                // lop con tu dien giai (trai moc lai / XP dong)
    bool               auxFlag  = false;            // lop con tu dien giai (co trai chua)
};

// Lop co so TRUU TUONG cho moi loai cay.
class Plant {
public:
    explicit Plant(SpeciesInfo info) : info_(std::move(info)) {}
    virtual ~Plant() = default;
    Plant(const Plant&) = delete;
    Plant& operator=(const Plant&) = delete;

    // ---- Cac ham ao: moi loai cay tu quyet dinh (DA HINH) ----
    virtual PlantKind    kind() const = 0;
    virtual int          frameIndex() const;      // khung anh can ve (0-based)
    virtual bool         canKeep() const = 0;     // sau khi thu hoach co the de lai khong
    virtual HarvestResult harvest() = 0;

    // ---- Thoi gian: online va offline dung CHUNG 1 ham, chi khac rate/offline ----
    // online : advance(phut_troi_qua, 1.0, false)
    // offline: advance(min(phut_vang, kOfflineMaxMinutes), kOfflineRate, true)
    // Ben trong chia nho thanh cac buoc 1 phut de xu ly dung cac nguong.
    void advance(Minutes minutes, double rate = 1.0, bool offline = false);

    // ---- Hanh dong cua nguoi choi ----
    void waterPlant();
    bool wouldDieIfFertilized() const;   // UI goi truoc de hien canh bao o lan thu 4
    void fertilize();                    // co the lam cay chet
    bool removePest(std::size_t index);  // bam vao sau
    void addPests(int count);            // PestEvent goi

    // ---- Truy van ----
    const SpeciesInfo& species() const { return info_; }
    double water()    const { return water_; }
    double nutrient() const { return nutrient_; }
    double health()   const { return health_; }
    double growthProgress() const { return growthProgress_; }
    Stage  stage()    const { return stage_; }
    bool   isMature() const { return stage_ == Stage::Mature; }
    bool   isWithered() const { return stage_ == Stage::Withered; }
    const std::vector<Pest>& pests() const { return pests_; }

    PlantState state() const;
    void       setState(const PlantState& s);

protected:
    virtual void onStep(Minutes dt) { (void)dt; }  // lop con xu ly rieng moi buoc
    virtual void onMature() {}                     // goi 1 lan khi cay vua ra hoa/trai
    int  priceNow(int base) const { return static_cast<int>(base * health_ / 100.0); }

    SpeciesInfo info_;
    double water_ = 60, nutrient_ = 60, health_ = 100;
    double growthProgress_ = 0;
    Stage  stage_ = Stage::Seed;
    std::vector<Pest>   pests_;
    double minutesSinceFertilized_ = 0;
    std::deque<double>  recentFertilizeAges_;
    double minutesSincePestSpawn_ = 0;
    double auxTimer_ = 0;
    bool   auxFlag_  = false;

private:
    void step(Minutes dt, double rate, bool offline);  // 1 buoc nho
    void updateStage();
};

// --- Ba loai cay ---
class Crop : public Plant {              // thu hoach 1 lan, slot tro lai trong
public:
    using Plant::Plant;
    PlantKind kind() const override { return PlantKind::Crop; }
    bool canKeep() const override { return false; }
    HarvestResult harvest() override;
};

class FruitTree : public Plant {         // hai trai, trai moc lai, co the de lai
public:
    using Plant::Plant;
    PlantKind kind() const override { return PlantKind::FruitTree; }
    bool canKeep() const override { return true; }
    HarvestResult harvest() override;
    bool hasFruit() const { return auxFlag_; }
    int  frameIndex() const override;
protected:
    void onStep(Minutes dt) override;
    void onMature() override { auxFlag_ = true; }
};

class OrnamentalPlant : public Plant {   // cay canh: khong ban, cho XP thu dong
public:
    using Plant::Plant;
    PlantKind kind() const override { return PlantKind::Ornamental; }
    bool canKeep() const override { return true; }
    HarvestResult harvest() override;    // thu XP da dong
protected:
    void onStep(Minutes dt) override;
};

} // namespace pg
