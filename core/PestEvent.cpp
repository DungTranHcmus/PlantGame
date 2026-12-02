#include "PestEvent.h"
#include <algorithm>

namespace pg {

int PestEvent::onLogin(Garden& garden, Minutes awayMinutes, std::mt19937& rng) {
    if (awayMinutes < cfg::kPestAwayThresholdMin) return 0;
    const int perPlant = std::min(cfg::kPestMax, 1 + static_cast<int>(awayMinutes / 60.0 / 2.0));
    std::uniform_real_distribution<double> roll(0.0, 1.0);
    int total = 0;
    for (int i = 0; i < garden.unlockedCount(); ++i) {
        Plant* p = garden.slot(i).plant();
        if (!p || p->isWithered()) continue;
        if (roll(rng) < cfg::kPestChance) {
            const std::size_t before = p->pests().size();
            p->addPests(perPlant);
            total += static_cast<int>(p->pests().size() - before);
        }
    }
    return total;
}

} // namespace pg
