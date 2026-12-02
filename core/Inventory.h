#pragma once
#include <map>
#include <string>

namespace pg {

class Inventory {
public:
    void add(const std::string& itemId, int qty = 1) { items_[itemId] += qty; }
    bool remove(const std::string& itemId, int qty = 1);
    int  count(const std::string& itemId) const;
    bool has(const std::string& itemId) const { return count(itemId) > 0; }
    const std::map<std::string, int>& all() const { return items_; }
    void clear() { items_.clear(); }

private:
    std::map<std::string, int> items_;
};

} // namespace pg
