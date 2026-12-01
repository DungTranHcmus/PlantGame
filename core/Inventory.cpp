#include "Inventory.h"

namespace pg {

bool Inventory::remove(const std::string& itemId, int qty) {
    auto it = items_.find(itemId);
    if (it == items_.end() || it->second < qty) return false;
    it->second -= qty;
    if (it->second == 0) items_.erase(it);
    return true;
}

int Inventory::count(const std::string& itemId) const {
    auto it = items_.find(itemId);
    return it == items_.end() ? 0 : it->second;
}

} // namespace pg
