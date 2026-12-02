#pragma once
#include <string>
#include <vector>
#include "Common.h"
#include "Garden.h"
#include "Inventory.h"
#include "LevelSystem.h"

namespace pg {

class Player {
public:
    explicit Player(std::string username);   // nhan san pot_default va bg_default

    const std::string& username() const { return username_; }
    void setUsername(std::string n) { username_ = std::move(n); }

    int  coins() const { return coins_; }
    void setCoins(int c) { coins_ = c; }          // dung khi nap file
    void addCoins(int c) { coins_ += c; }
    bool spendCoins(int c);                       // false neu khong du tien

    const Progress& progress() const { return progress_; }
    Progress&       progress()       { return progress_; }
    std::vector<LevelReward> addXp(int xp);       // cong XP, nhan thuong khi len level

    Inventory&       inventory()       { return inventory_; }
    const Inventory& inventory() const { return inventory_; }
    Garden&          garden()          { return garden_; }
    const Garden&    garden()    const { return garden_; }

    // ---- Hanh dong tren khu vuon (slot 0-based) ----
    bool         buyNextSlot();                                      // tru tien, mo them 1 slot
    bool         plantSeed(int slot, const std::string& speciesId);  // tieu 1 "seed_<loai>"
    bool         waterSlot(int slot);                                // +1 XP neu nuoc < 80%
    bool         useFertilizer(int slot);                            // tieu 1 "fertilizer"
    bool         removePest(int slot, std::size_t pestIndex);        // +XP
    HarvestResult harvest(int slot);                                 // cong coins + XP, don slot neu can
    bool         shovel(int slot);                                   // xuc cay

    // ---- Trang tri (chi dung duoc do da so huu) ----
    bool equipPot(int slot, const std::string& potId);
    bool equipDecor(int slot, const std::string& decorId);           // "" de go
    bool equipBackground(const std::string& bgId);
    const std::string& backgroundId() const { return backgroundId_; }
    void setBackground(std::string id) { backgroundId_ = std::move(id); }

    Timestamp lastLogout() const { return lastLogout_; }
    void setLastLogout(Timestamp t) { lastLogout_ = t; }

private:
    bool validSlot(int slot) const { return slot >= 0 && slot < garden_.unlockedCount(); }

    std::string username_;
    int         coins_ = cfg::kStartCoins;
    Progress    progress_;
    Inventory   inventory_;
    Garden      garden_;
    std::string backgroundId_ = "bg_default";
    Timestamp   lastLogout_ = 0;
};

} // namespace pg
