#pragma once
// Nhiem vu hang ngay: moi ngay (theo gio may) co kCount nhiem vu.
//   - Nhiem vu 0 luon la "Daily login": da xong san khi sinh ra, chi viec bam nhan thuong.
//   - Hai nhiem vu con lai chon ngau nhien, khac loai nhau: Water / Fertilize / Plant / Harvest / EarnCoins.
// core/ khong biet gio may: MainWindow tinh "dayKey" (so nguyen doi vao 0h00) roi dua vao refresh().
// Tien do duoc cong boi Player (xem Player.cpp): moi hanh dong thanh cong goi quests_.record(...).
#include <array>
#include <cstddef>
#include <random>

namespace pg {

enum class QuestType { Login, Water, Fertilize, Plant, Harvest, EarnCoins };

struct Quest {
    QuestType type = QuestType::Login;
    int  target = 1;
    int  progress = 0;
    int  rewardCoins = 0;
    int  rewardXp = 0;
    bool claimed = false;

    bool done() const { return progress >= target; }
    bool claimable() const { return done() && !claimed; }
};

struct QuestReward {
    int coins = 0;
    int xp = 0;
};

class DailyQuests {
public:
    static constexpr int kCount = 3;

    int  dayKey() const { return dayKey_; }
    const Quest& at(int i) const { return quests_.at(static_cast<std::size_t>(i)); }
    const std::array<Quest, kCount>& all() const { return quests_; }

    // Sang ngay moi (dayKey khac lan truoc) -> sinh bo nhiem vu moi, tra true. Cung ngay: giu nguyen, tra false.
    bool refresh(int dayKey, std::mt19937& rng);

    // Cong tien do cho moi nhiem vu thuoc loai nay (toi da bang target). amount <= 0 bi bo qua.
    void record(QuestType type, int amount = 1);

    // Nhan thuong nhiem vu index: chi khi da xong va chua nhan. Chi danh dau da nhan, viec cong
    // coins/XP la cua Player::claimQuest.
    bool claim(int index, QuestReward& out);

    // Dung khi nap file
    void restore(int dayKey, const std::array<Quest, kCount>& quests) { dayKey_ = dayKey; quests_ = quests; }

private:
    int dayKey_ = -1;                       // -1: chua tung sinh nhiem vu
    std::array<Quest, kCount> quests_{};
};

} // namespace pg
