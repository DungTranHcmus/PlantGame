#pragma once
#include <string>

namespace pg {

enum class ItemType { Seed, Fertilizer, PotSkin, PlantDecor, Background };

// Lop co so truu tuong cho moi thu ban o Shop
class Item {
public:
    Item(std::string id, std::string name, int price, int unlockLevel = 1)
        : id_(std::move(id)), name_(std::move(name)), price_(price), unlockLevel_(unlockLevel) {}
    virtual ~Item() = default;

    virtual ItemType type() const = 0;

    const std::string& id()   const { return id_; }
    const std::string& name() const { return name_; }
    int  price()       const { return price_; }
    int  unlockLevel() const { return unlockLevel_; }

private:
    std::string id_, name_;
    int price_;
    int unlockLevel_;
};

class Seed : public Item {
public:
    Seed(std::string id, std::string name, int price, std::string speciesId, int unlockLevel = 1)
        : Item(std::move(id), std::move(name), price, unlockLevel), speciesId_(std::move(speciesId)) {}
    ItemType type() const override { return ItemType::Seed; }
    const std::string& speciesId() const { return speciesId_; }
private:
    std::string speciesId_;
};

class Fertilizer : public Item {
public:
    using Item::Item;
    ItemType type() const override { return ItemType::Fertilizer; }
};

// Do trang tri co anh: nhom chung de khong lap code
class Cosmetic : public Item {
public:
    Cosmetic(std::string id, std::string name, int price, std::string assetPath, int unlockLevel = 1)
        : Item(std::move(id), std::move(name), price, unlockLevel), assetPath_(std::move(assetPath)) {}
    const std::string& assetPath() const { return assetPath_; }
private:
    std::string assetPath_;
};

class PotSkin    : public Cosmetic { public: using Cosmetic::Cosmetic; ItemType type() const override { return ItemType::PotSkin; } };
class PlantDecor : public Cosmetic { public: using Cosmetic::Cosmetic; ItemType type() const override { return ItemType::PlantDecor; } };
class Background : public Cosmetic { public: using Cosmetic::Cosmetic; ItemType type() const override { return ItemType::Background; } };

} // namespace pg
