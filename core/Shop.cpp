#include "Shop.h"
#include "Player.h"
#include "Species.h"

namespace pg {
namespace {

int seedUnlockLevel(const std::string& speciesId) {
    if (speciesId == "carrot")   return 2;
    if (speciesId == "tomato")   return 3;
    if (speciesId == "cabbage")  return 4;
    if (speciesId == "pepper")   return 6;
    if (speciesId == "eggplant") return 8;
    if (speciesId == "cucumber") return 10;
    if (speciesId == "pumpkin")  return 12;
    return 1;                                   // radish
}

bool isCosmetic(ItemType t) {
    return t == ItemType::PotSkin || t == ItemType::PlantDecor || t == ItemType::Background;
}

} // namespace

Shop::Shop() {
    for (const SpeciesInfo& s : speciesCatalog())
        items_.push_back(std::make_unique<Seed>("seed_" + s.id, s.displayName, s.seedPrice,
                                                s.id, seedUnlockLevel(s.id)));

    items_.push_back(std::make_unique<Fertilizer>("fertilizer", "Phan bon", 15, 1));

    // asset cua do trang tri se bo sung sau; assetPath la cho giu cho
    items_.push_back(std::make_unique<PotSkin>("pot_clay", "Chau dat nung", 50,  "assets/pots/pot_clay.png", 1));
    items_.push_back(std::make_unique<PotSkin>("pot_blue", "Chau xanh",     120, "assets/pots/pot_blue.png", 5));
    items_.push_back(std::make_unique<PotSkin>("pot_gold", "Chau vang",     400, "assets/pots/pot_gold.png", 15));

    items_.push_back(std::make_unique<PlantDecor>("decor_flag",    "La co nho", 80,  "assets/decor/flag.png",    1));
    items_.push_back(std::make_unique<PlantDecor>("decor_lantern", "Den long",  150, "assets/decor/lantern.png", 5));
    items_.push_back(std::make_unique<PlantDecor>("decor_fence",   "Hang rao",  250, "assets/decor/fence.png",   10));

    items_.push_back(std::make_unique<Background>("bg_forest", "Khu rung",    200, "assets/backgrounds/forest.png", 1));
    items_.push_back(std::make_unique<Background>("bg_sunset", "Hoang hon",   300, "assets/backgrounds/sunset.png", 8));
    items_.push_back(std::make_unique<Background>("bg_night",  "Dem sao",     500, "assets/backgrounds/night.png",  15));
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
