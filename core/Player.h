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
    explicit Player(std::string username) : username_(std::move(username)) {}

    const std::string& username() const { return username_; }
    void setUsername(std::string n) { username_ = std::move(n); }

    int  coins() const { return coins_; }
    void addCoins(int c) { coins_ += c; }
    bool spendCoins(int c);                       // false neu khong du tien

    const Progress& progress() const { return progress_; }
    Progress&       progress()       { return progress_; }
    std::vector<LevelReward> addXp(int xp);       // cong XP va nhan thuong len level

    Inventory&       inventory()       { return inventory_; }
    const Inventory& inventory() const { return inventory_; }
    Garden&          garden()          { return garden_; }
    const Garden&    garden()    const { return garden_; }

    bool buyNextSlot();                           // tru tien, mo them 1 slot

    const std::string& backgroundId() const { return backgroundId_; }
    void setBackground(std::string id) { backgroundId_ = std::move(id); }

    Timestamp lastLogout() const { return lastLogout_; }
    void setLastLogout(Timestamp t) { lastLogout_ = t; }

private:
    std::string username_;
    int         coins_ = cfg::kStartCoins;
    Progress    progress_;
    Inventory   inventory_;
    Garden      garden_;
    std::string backgroundId_ = "bg_default";
    Timestamp   lastLogout_ = 0;
};

} // namespace pg
