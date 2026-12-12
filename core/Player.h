#pragma once
#include <random>
#include <string>
#include <utility>
#include <vector>
#include "Common.h"
#include "Achievements.h"
#include "BugHunt.h"
#include "Collection.h"
#include "DailyQuests.h"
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

    // Phan thuong len level sinh ra boi cac hanh dong (thu hoach, tuoi, go sau...) ma UI chua bao cho nguoi choi.
    // Lay 1 lan: goi xong thi danh sach rong lai (UI goi sau moi hanh dong de hien "Level up!").
    std::vector<LevelReward> takeRewards() { return std::exchange(pendingRewards_, {}); }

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
    bool equipBackground(const std::string& bgId);
    const std::string& backgroundId() const { return backgroundId_; }
    void setBackground(std::string id) { backgroundId_ = std::move(id); }

    Timestamp lastLogout() const { return lastLogout_; }
    void setLastLogout(Timestamp t) { lastLogout_ = t; }

    // ---- Nhiem vu hang ngay ----
    const DailyQuests& quests() const { return quests_; }
    DailyQuests&       quests()       { return quests_; }                    // SaveManager dung khi nap file
    bool refreshQuests(int dayKey, std::mt19937& rng) { return quests_.refresh(dayKey, rng); }   // true: ngay moi
    bool claimQuest(int index, QuestReward& out);                            // cong coins + XP (level up xem takeRewards)

    // ---- Thanh tich ----
    // Tien do lay thang tu du lieu Player (xem Achievements.cpp). index = vi tri trong achievementDefs().
    int  achievementProgress(int index) const;            // da gioi han <= target
    bool achievementDone(int index) const;
    bool achievementClaimed(int index) const;
    bool achievementClaimable(int index) const { return achievementDone(index) && !achievementClaimed(index); }
    int  claimableAchievements() const;                   // so thanh tich dang cho nhan thuong
    // Cac thanh tich vua dat target ma chua bao: tra ve 1 lan (goi xong thi danh dau da bao).
    // UI goi sau moi hanh dong / moi giay de hien "New Achievement Unlock".
    std::vector<int> takeNewAchievements();
    bool claimAchievement(int index, QuestReward& out);   // cong coins + XP (level up xem takeRewards)
    const AchievementLog& achievements() const { return achievements_; }
    AchievementLog&       achievements()       { return achievements_; }   // SaveManager dung khi nap file

    // ---- Index (album suu tam cay) ----
    const Collection& collection() const { return collection_; }
    Collection&       collection()       { return collection_; }             // SaveManager dung khi nap file

    // ---- Mini-game Bat sau ----
    bool      canHunt(Timestamp now) const { return secondsUntilHunt(now) == 0; }
    Timestamp secondsUntilHunt(Timestamp now) const;                  // 0 neu choi duoc ngay
    std::vector<LevelReward> claimHunt(const HuntResult& r, Timestamp now);   // cong coins + XP, bat dau cho
    Timestamp huntReadyAt() const { return huntReadyAt_; }
    void      setHuntReadyAt(Timestamp t) { huntReadyAt_ = t; }       // dung khi nap file
    int       bugsCaught() const { return bugsCaught_; }
    void      setBugsCaught(int n) { bugsCaught_ = n; }

private:
    bool validSlot(int slot) const { return slot >= 0 && slot < garden_.unlockedCount(); }

    std::string username_;
    int         coins_ = cfg::kStartCoins;
    Progress    progress_;
    Inventory   inventory_;
    Garden      garden_;
    std::string backgroundId_ = "bg_default";
    Timestamp   lastLogout_ = 0;
    Timestamp   huntReadyAt_ = 0;   // gio that (giay): sau moc nay moi duoc choi Bat sau
    int         bugsCaught_ = 0;    // tong so sau da bat (de sau nay lam thanh tich / suu tam)
    DailyQuests quests_;
    AchievementLog achievements_;                 // co "da bao" / "da nhan" tung thanh tich
    Collection  collection_;                      // loai cay da trong / da thu hoach (Index)
    std::vector<LevelReward> pendingRewards_;     // xem takeRewards()
};

} // namespace pg
