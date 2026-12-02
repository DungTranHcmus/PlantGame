#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Item.h"

namespace pg {

class Player;

enum class BuyResult { Ok, NotFound, NotEnoughCoins, LevelTooLow, AlreadyOwned };

class Shop {
public:
    Shop();                                        // nap danh muc mac dinh
    const Item* find(const std::string& id) const;
    std::vector<const Item*> list(ItemType type) const;
    BuyResult buy(Player& player, const std::string& itemId, int qty = 1) const;

private:
    std::vector<std::unique_ptr<Item>> items_;
};

} // namespace pg
