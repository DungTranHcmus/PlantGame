#include "Collection.h"
#include <algorithm>

namespace pg {

void Collection::recordPlanted(const std::string& id) {
    if (id.empty()) return;
    int& n = entries_[id].planted;
    n = std::min(n + 1, kMaxCount);
}

void Collection::recordHarvested(const std::string& id) {
    if (id.empty()) return;
    CollectionEntry& e = entries_[id];
    e.harvested = std::min(e.harvested + 1, kMaxCount);
    if (e.planted < 1) e.planted = 1;       // thu hoach duoc thi chac chan da trong (phong khi save cu thieu so lan trong)
}

void Collection::markSeen(const std::string& id) {
    if (id.empty()) return;
    CollectionEntry& e = entries_[id];
    if (e.planted < 1) e.planted = 1;
}

int Collection::planted(const std::string& id) const {
    const auto it = entries_.find(id);
    return it == entries_.end() ? 0 : it->second.planted;
}

int Collection::harvested(const std::string& id) const {
    const auto it = entries_.find(id);
    return it == entries_.end() ? 0 : it->second.harvested;
}

DiscoverState Collection::stateOf(const std::string& id) const {
    if (harvested(id) > 0) return DiscoverState::Harvested;
    if (planted(id) > 0)   return DiscoverState::Planted;
    return DiscoverState::Unknown;
}

int Collection::discoveredCount() const {
    int n = 0;
    for (const SpeciesInfo& s : speciesCatalog())
        if (stateOf(s.id) != DiscoverState::Unknown) ++n;
    return n;
}

int Collection::completedCount() const {
    int n = 0;
    for (const SpeciesInfo& s : speciesCatalog())
        if (stateOf(s.id) == DiscoverState::Harvested) ++n;
    return n;
}

} // namespace pg
