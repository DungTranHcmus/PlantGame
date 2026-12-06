#include "DailyQuests.h"
#include <algorithm>
#include <vector>

namespace pg {
namespace {

// Moi loai nhiem vu: khoang muc tieu + thuong. Muon can bang game: sua bang nay.
struct Spec {
    QuestType type;
    int minTarget, maxTarget, step;     // muc tieu chon trong [min, max], cach nhau "step"
    int coinsPerUnit;                   // thuong coins = coinsPerUnit * target / unitDiv
    int xpPerUnit;
    int unitDiv;                        // 1 voi dem hanh dong; > 1 voi EarnCoins (target tinh bang coins)
};

constexpr Spec kPool[] = {
    {QuestType::Water,     3,   6,  1, 5,  1, 1},     // Water x3..6      -> 15..30 coins
    {QuestType::Fertilize, 1,   2,  1, 15, 3, 1},     // Fertilize x1..2  -> 15..30 coins
    {QuestType::Plant,     1,   2,  1, 12, 4, 1},     // Plant x1..2      -> 12..24 coins
    {QuestType::Harvest,   1,   3,  1, 20, 5, 1},     // Harvest x1..3    -> 20..60 coins
    {QuestType::EarnCoins, 50, 150, 25, 1, 1, 5},     // Earn 50..150     -> 10..30 coins (xp = target / 10)
};

constexpr int kLoginCoins = 10;
constexpr int kLoginXp = 3;

Quest makeQuest(const Spec& s, std::mt19937& rng) {
    const int steps = (s.maxTarget - s.minTarget) / s.step;
    std::uniform_int_distribution<int> pick(0, steps);
    Quest q;
    q.type = s.type;
    q.target = s.minTarget + pick(rng) * s.step;
    q.rewardCoins = s.coinsPerUnit * q.target / s.unitDiv;
    q.rewardXp = (s.type == QuestType::EarnCoins) ? q.target / 10 : s.xpPerUnit * q.target;
    return q;
}

} // namespace

bool DailyQuests::refresh(int dayKey, std::mt19937& rng) {
    if (dayKey == dayKey_) return false;
    dayKey_ = dayKey;

    Quest login;                                    // nhiem vu dang nhap: xong san
    login.type = QuestType::Login;
    login.target = 1;
    login.progress = 1;
    login.rewardCoins = kLoginCoins;
    login.rewardXp = kLoginXp;
    quests_[0] = login;

    std::vector<const Spec*> pool;                  // chon ngau nhien kCount - 1 loai KHAC NHAU
    for (const Spec& s : kPool) pool.push_back(&s);
    std::shuffle(pool.begin(), pool.end(), rng);
    for (int i = 1; i < kCount; ++i)
        quests_[static_cast<std::size_t>(i)] = makeQuest(*pool[static_cast<std::size_t>(i - 1)], rng);
    return true;
}

void DailyQuests::record(QuestType type, int amount) {
    if (amount <= 0) return;
    for (Quest& q : quests_)
        if (q.type == type && !q.claimed) q.progress = std::min(q.target, q.progress + amount);
}

bool DailyQuests::claim(int index, QuestReward& out) {
    if (index < 0 || index >= kCount) return false;
    Quest& q = quests_[static_cast<std::size_t>(index)];
    if (!q.claimable()) return false;
    q.claimed = true;
    out.coins = q.rewardCoins;
    out.xp = q.rewardXp;
    return true;
}

} // namespace pg
