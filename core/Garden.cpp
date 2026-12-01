#include "Garden.h"

namespace pg {

int Garden::nextSlotPrice() const {
    if (!canUnlockMore()) return 0;
    return cfg::kSlotPrices[unlocked_ - cfg::kStartSlots];   // slot 2 -> [0], slot 3 -> [1] ...
}

void Garden::advanceAll(Minutes minutes, double rate, bool offline) {
    for (int i = 0; i < unlocked_; ++i)
        if (Plant* p = slots_[i].plant()) p->advance(minutes, rate, offline);
}

} // namespace pg
