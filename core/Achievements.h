#pragma once
// Thanh tich (Achievement): danh sach co dinh + trang thai "da bao" / "da nhan thuong" cua tung cai.
//   - Tien do KHONG luu: lay thang tu du lieu Player da co (level, sau da bat, so chau da mo...), chi tang chu khong giam.
//   - Chi luu 2 co moi thanh tich: announced (da hien thong bao tren man hinh) va claimed (da nhan thuong).
//   - Khi tien do dat target: Player::takeNewAchievements() tra ve de UI bao 1 lan, nguoi choi bam Claim de nhan.
// core/ khong biet gi ve giao dien; muon them / sua thanh tich: chi viec sua bang trong Achievements.cpp.
#include <map>
#include <string>
#include <vector>

namespace pg {

class Player;

struct AchievementDef {
    const char* id;                         // khoa on dinh, dung trong file save (KHONG doi sau khi phat hanh)
    const char* name;
    const char* desc;
    int         target;
    int         rewardCoins;
    int         rewardXp;
    int       (*value)(const Player&);      // tien do hien tai
};

const std::vector<AchievementDef>& achievementDefs();

struct AchievementState {
    bool announced = false;                 // da bao "New Achievement Unlock" tren man hinh
    bool claimed = false;                   // da nhan thuong
};

class AchievementLog {
public:
    AchievementState get(const std::string& id) const {
        const auto it = states_.find(id);
        return it == states_.end() ? AchievementState{} : it->second;
    }
    void markAnnounced(const std::string& id) { states_[id].announced = true; }
    void markClaimed(const std::string& id) { AchievementState& s = states_[id]; s.announced = true; s.claimed = true; }

    const std::map<std::string, AchievementState>& all() const { return states_; }
    void restore(std::map<std::string, AchievementState> s) { states_ = std::move(s); }   // dung khi nap file

private:
    std::map<std::string, AchievementState> states_;
};

} // namespace pg
