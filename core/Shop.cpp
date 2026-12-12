#include "Shop.h"
#include "Player.h"
#include "Species.h"

namespace pg {
namespace {

// Cap do mo khoa hat giong (cay khong co trong bang = cap 1). Them cay moi: them 1 dong vao day.
int seedUnlockLevel(const std::string& speciesId) {
    struct Unlock { const char* id; int level; };
    static const Unlock kUnlock[] = {
        {"carrot", 2},   {"tomato", 3},  {"cabbage", 4},  {"salad", 5},   {"peas", 5},
        {"pepper", 6},   {"spinach", 7}, {"eggplant", 8}, {"wheat", 8},   {"onion", 9},
        {"cucumber", 10}, {"potato", 11}, {"pumpkin", 12}, {"corn", 13},  {"cosmo", 14},
        {"beet", 15},    {"daisy", 16},  {"watermelon", 17}, {"sunflower", 18}, {"lily", 20},
        {"lavender", 22}, {"daffodil", 24},
        {"pansy", 26},   {"poppy", 28},  {"tulip", 30},   {"lilyofthevalley", 32},
        {"rose", 34},    {"orchid", 36},
    };
    for (const Unlock& u : kUnlock)
        if (speciesId == u.id) return u.level;
    return 1;                                   // radish
}

bool isCosmetic(ItemType t) {
    return t == ItemType::PotSkin || t == ItemType::Background;
}

} // namespace

Shop::Shop() {
    for (const SpeciesInfo& s : speciesCatalog())
        items_.push_back(std::make_unique<Seed>("seed_" + s.id, s.displayName, s.seedPrice,
                                                s.id, seedUnlockLevel(s.id)));

    items_.push_back(std::make_unique<Fertilizer>("fertilizer", "Fertilizer", 15, 1));

    // Skin chau: anh that nam o assets/pots (chau mac dinh "pot_default" = chau1.png, khong ban)
    items_.push_back(std::make_unique<PotSkin>("pot_bunny",    "Bunny pot",         50,  "assets/pots/chau_bunny.png",     1));
    items_.push_back(std::make_unique<PotSkin>("pot_mushroom", "Mushroom pot",      120, "assets/pots/chau_murshroom.png", 5));
    items_.push_back(std::make_unique<PotSkin>("pot_octopus",  "Octopus pot",       200, "assets/pots/chau_octopus.png",   8));
    items_.push_back(std::make_unique<PotSkin>("pot_capybara", "Capybara pot",      300, "assets/pots/chau_cappy.png",     12));
    items_.push_back(std::make_unique<PotSkin>("pot_hollow",   "Hollow Knight pot", 400, "assets/pots/chau_hollow.png",    15));

    // Bo nen nha kinh: mua 1 lan la doi ca man login, chon slot va man choi (xem ui/BackgroundThemes.h)
    items_.push_back(std::make_unique<Background>("bg_greenhouse", "Green House", 400, "assets/backgrounds/greenhouse.png", 5));
}

const Item* Shop::find(const std::string& id) const {
    for (const auto& it : items_)
        if (it->id() == id) return it.get();
    return nullptr;
}

std::vector<const Item*> Shop::list(ItemType type) const {
    std::vector<const Item*> out;
    for (const auto& it : items_)
        if (it->type() == type) out.push_back(it.get());
    return out;
}

BuyResult Shop::buy(Player& player, const std::string& itemId, int qty) const {
    const Item* item = find(itemId);
    if (!item || qty <= 0) return BuyResult::NotFound;
    const bool cosmetic = isCosmetic(item->type());
    if (cosmetic) {
        if (player.inventory().has(itemId)) return BuyResult::AlreadyOwned;
        qty = 1;                                       // do trang tri chi mua 1 lan
    }
    if (player.progress().level < item->unlockLevel()) return BuyResult::LevelTooLow;
    if (!player.spendCoins(item->price() * qty)) return BuyResult::NotEnoughCoins;
    player.inventory().add(itemId, qty);
    return BuyResult::Ok;
}

} // namespace pg
