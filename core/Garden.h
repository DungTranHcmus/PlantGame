#pragma once
#include <vector>
#include "Config.h"
#include "GardenSlot.h"

namespace pg {

class Garden {
public:
    Garden() : slots_(cfg::kMaxSlots) {}

    int unlockedCount() const { return unlocked_; }
    bool canUnlockMore() const { return unlocked_ < cfg::kMaxSlots; }
    int  nextSlotPrice() const;               // 0 neu da mo het
    void unlockNext() { if (canUnlockMore()) ++unlocked_; }
    void setUnlockedCount(int n) { unlocked_ = n; }

    GardenSlot&       slot(int i)       { return slots_.at(i); }
    const GardenSlot& slot(int i) const { return slots_.at(i); }

    // Goi plant->advance() cho moi cay ma KHONG can biet loai nao
    void advanceAll(Minutes minutes, double rate = 1.0, bool offline = false);

private:
    std::vector<GardenSlot> slots_;
    int unlocked_ = cfg::kStartSlots;
};

} // namespace pg
