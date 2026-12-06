// Kiem thu nhiem vu hang ngay (khong can Qt).
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include "../core/DailyQuests.h"
#include "../core/Player.h"
#include "../core/SaveManager.h"

using namespace pg;
namespace fs = std::filesystem;

static int g_fail = 0;
#define CHECK(cond, msg) do { \
    if (cond) std::printf("  [OK]   %s\n", msg); \
    else { std::printf("  [FAIL] %s  (dong %d)\n", msg, __LINE__); ++g_fail; } } while (0)

static std::array<Quest, 3> custom(QuestType a, int ta, QuestType b, int tb) {
    std::array<Quest, 3> q{};
    q[0].type = QuestType::Login; q[0].target = 1; q[0].progress = 1; q[0].rewardCoins = 10; q[0].rewardXp = 3;
    q[1].type = a; q[1].target = ta; q[1].rewardCoins = 20; q[1].rewardXp = 5;
    q[2].type = b; q[2].target = tb; q[2].rewardCoins = 30; q[2].rewardXp = 6;
    return q;
}

int main() {
    std::printf("== T1: sinh nhiem vu hop le (thu 300 hat giong) ==\n");
    {
        bool ok = true, distinct = true, loginDone = true, inRange = true;
        for (unsigned seed = 0; seed < 300; ++seed) {
            std::mt19937 rng(seed);
            DailyQuests d;
            ok = ok && d.refresh(1000, rng);
            const Quest& l = d.at(0);
            loginDone = loginDone && l.type == QuestType::Login && l.claimable();
            distinct = distinct && d.at(1).type != d.at(2).type
                       && d.at(1).type != QuestType::Login && d.at(2).type != QuestType::Login;
            for (int i = 1; i < 3; ++i) {
                const Quest& q = d.at(i);
                inRange = inRange && q.target >= 1 && q.progress == 0 && !q.claimed
                          && q.rewardCoins > 0 && q.rewardXp >= 0;
                if (q.type == QuestType::EarnCoins) inRange = inRange && q.target >= 50 && q.target <= 150 && q.target % 25 == 0;
                else                                inRange = inRange && q.target <= 6;
            }
        }
        CHECK(ok, "lan dau refresh() tra true");
        CHECK(loginDone, "nhiem vu 0 la Login, xong san, nhan duoc ngay");
        CHECK(distinct, "2 nhiem vu con lai khac loai nhau, khong phai Login");
        CHECK(inRange, "muc tieu va thuong nam trong khoang quy dinh");

        std::mt19937 a(77), b(77);
        DailyQuests x, y; x.refresh(5, a); y.refresh(5, b);
        bool same = true;
        for (int i = 0; i < 3; ++i) same = same && x.at(i).type == y.at(i).type && x.at(i).target == y.at(i).target;
        CHECK(same, "cung hat giong -> cung bo nhiem vu");
    }

    std::printf("== T2: cung ngay giu nguyen, sang ngay moi doi bo moi ==\n");
    {
        std::mt19937 rng(3);
        DailyQuests d;
        d.refresh(10, rng);
        QuestReward r;
        d.claim(0, r);
        d.record(d.at(1).type, 1);
        const int p = d.at(1).progress;
        CHECK(!d.refresh(10, rng), "cung dayKey: tra false");
        CHECK(d.at(0).claimed && d.at(1).progress == p, "cung ngay: tien do va trang thai da nhan duoc giu");
        CHECK(d.refresh(11, rng) && d.dayKey() == 11, "dayKey khac: tra true, doi bo moi");
        CHECK(!d.at(0).claimed && d.at(0).claimable() && d.at(1).progress == 0, "bo moi: Login lai san sang, cac nhiem vu khac ve 0");
    }

    std::printf("== T3: record() ==\n");
    {
        DailyQuests d;
        d.restore(1, custom(QuestType::Water, 3, QuestType::Harvest, 2));
        d.record(QuestType::Water);
        d.record(QuestType::Water, 5);
        CHECK(d.at(1).progress == 3 && d.at(1).done(), "tien do bi chan o muc tieu (khong vuot 3/3)");
        CHECK(d.at(2).progress == 0, "loai khac khong bi anh huong");
        d.record(QuestType::Harvest, 0);
        d.record(QuestType::Harvest, -4);
        CHECK(d.at(2).progress == 0, "amount <= 0 bi bo qua");
        d.record(QuestType::Harvest, 1);
        CHECK(d.at(2).progress == 1 && !d.at(2).done(), "harvest 1/2: chua xong");
    }

    std::printf("== T4: claim() ==\n");
    {
        DailyQuests d;
        d.restore(1, custom(QuestType::Plant, 2, QuestType::Water, 3));
        QuestReward r;
        CHECK(!d.claim(1, r), "chua xong thi khong nhan duoc");
        CHECK(!d.claim(-1, r) && !d.claim(3, r), "chi so ngoai khoang bi tu choi");
        CHECK(d.claim(0, r) && r.coins == 10 && r.xp == 3, "nhan Login: coins/xp dung");
        CHECK(!d.claim(0, r), "khong nhan 2 lan");
        d.record(QuestType::Plant, 2);
        CHECK(d.claim(1, r) && r.coins == 20 && r.xp == 5, "xong roi thi nhan duoc");
    }

    std::printf("== T5: Player cong tien do dung luc ==\n");
    {
        Player p("anna");
        p.quests().restore(1, custom(QuestType::Plant, 50, QuestType::Water, 50));
        p.inventory().add("seed_radish", 3);
        p.inventory().add("fertilizer", 2);
        CHECK(p.plantSeed(0, "radish"), "trong cay");
        CHECK(p.quests().at(1).progress == 1, "trong cay -> Plant +1");
        CHECK(!p.plantSeed(0, "radish") && p.quests().at(1).progress == 1, "trong that bai khong tinh");

        p.garden().advanceAll(60);                           // nuoc tut xuong thap
        const int w0 = p.quests().at(2).progress;
        CHECK(p.waterSlot(0) && p.quests().at(2).progress == w0 + 1, "tuoi luc cay khat -> Water +1");
        for (int i = 0; i < 6 && p.garden().slot(0).plant()->water() < 80.0; ++i) p.waterSlot(0);
        const int w1 = p.quests().at(2).progress;
        CHECK(p.garden().slot(0).plant()->water() >= 80.0, "tuoi nhieu lan cho day nuoc");
        p.waterSlot(0);
        CHECK(p.quests().at(2).progress == w1, "tuoi luc nuoc da day khong tinh (chong cay luot)");

        Player q("bob");
        q.quests().restore(1, custom(QuestType::Fertilize, 2, QuestType::Harvest, 1));
        q.inventory().add("seed_radish", 1); q.inventory().add("fertilizer", 1);
        q.plantSeed(0, "radish");
        const int before = q.quests().at(1).progress;
        CHECK(q.useFertilizer(0) && q.quests().at(1).progress == before + 1, "bon phan -> Fertilize +1");
        CHECK(!q.useFertilizer(0) && q.quests().at(1).progress == before + 1, "het phan bon: that bai, khong tinh");
        Player h("hana");                                    // cay moi trong va cho chin (nhu test_game: 15 phut)
        h.quests().restore(1, custom(QuestType::Harvest, 1, QuestType::EarnCoins, 10));
        h.inventory().add("seed_radish", 1);
        h.plantSeed(0, "radish");
        h.garden().advanceAll(15);
        const int coins0 = h.coins();
        HarvestResult r = h.harvest(0);
        CHECK(r.success, "thu hoach duoc");
        CHECK(h.quests().at(1).done(), "thu hoach -> Harvest +1");
        CHECK(h.quests().at(2).progress == std::min(10, r.coins), "thu hoach -> EarnCoins += coins nhan duoc (toi da target)");
        CHECK(h.coins() >= coins0 + r.coins, "coins that su duoc cong");
    }

    std::printf("== T6: Player::claimQuest ==\n");
    {
        Player p("cara");
        std::mt19937 rng(1);
        p.refreshQuests(42, rng);
        const int coins0 = p.coins();
        QuestReward r;
        CHECK(p.claimQuest(0, r) && r.coins == 10 && p.coins() == coins0 + 10, "nhan Login: cong coins");
        CHECK(p.progress().xp >= 3 || p.progress().level > 1, "nhan Login: cong XP");
        CHECK(!p.claimQuest(0, r), "nhan lan 2: that bai, khong cong them");
        CHECK(p.coins() == coins0 + 10, "coins khong doi sau lan nhan that bai");

        Player lv("dan");
        lv.quests().restore(1, custom(QuestType::Plant, 1, QuestType::Water, 1));
        lv.quests().record(QuestType::Plant, 1);
        // XP rat lon -> len level: phan thuong len level phai vao takeRewards()
        std::array<Quest, 3> big = custom(QuestType::Plant, 1, QuestType::Water, 1);
        big[1].progress = 1; big[1].rewardXp = 100000;
        lv.quests().restore(1, big);
        const int lvl0 = lv.progress().level;
        lv.claimQuest(1, r);
        CHECK(lv.progress().level > lvl0, "XP lon thi len level");
        CHECK(!lv.takeRewards().empty(), "phan thuong len level di qua takeRewards() de UI hien 'Level up!'");
    }

    std::printf("== T7: luu / nap nhiem vu ==\n");
    {
        const std::string path = (fs::temp_directory_path() / "pg_quest_test.txt").string();
        Player a("eve");
        a.setHuntReadyAt(999); a.setBugsCaught(4);
        std::array<Quest, 3> qs = custom(QuestType::Harvest, 3, QuestType::EarnCoins, 100);
        qs[1].progress = 2; qs[2].progress = 100; qs[2].claimed = true;
        a.quests().restore(20260, qs);
        CHECK(SaveManager::save(a, path), "luu file");

        Player b("x");
        CHECK(SaveManager::load(b, path), "nap file");
        CHECK(b.quests().dayKey() == 20260, "dayKey khoi phuc");
        CHECK(b.quests().at(1).type == QuestType::Harvest && b.quests().at(1).target == 3 && b.quests().at(1).progress == 2,
              "tien do nhiem vu khoi phuc");
        CHECK(b.quests().at(2).type == QuestType::EarnCoins && b.quests().at(2).claimed, "trang thai 'da nhan' khoi phuc");
        CHECK(b.huntReadyAt() == 999 && b.bugsCaught() == 4, "khoi 'hunt' (Bat sau) van doc duoc cung voi quests");

        std::mt19937 rng(1);
        CHECK(!b.refreshQuests(20260, rng) && b.quests().at(1).progress == 2, "vao game cung ngay: giu tien do");
        CHECK(b.refreshQuests(20261, rng) && b.quests().at(1).progress == 0, "vao game ngay sau: bo moi");

        // file cu (chi co khoi hunt, hoac khong co gi): van nap duoc, quests ve mac dinh
        std::ifstream in(path); std::string all((std::istreambuf_iterator<char>(in)), {}); in.close();
        const auto qpos = all.rfind("quests ");
        CHECK(qpos != std::string::npos, "file moi co khoi quests");
        { std::ofstream out(path, std::ios::trunc); out << all.substr(0, qpos); }
        Player c("y");
        c.quests().restore(5, qs);
        CHECK(SaveManager::load(c, path), "file khong co khoi quests van nap duoc");
        CHECK(c.quests().dayKey() == -1 && c.huntReadyAt() == 999, "quests ve mac dinh, hunt van giu");
        { std::ofstream out(path, std::ios::trunc); out << all.substr(0, all.rfind("hunt ")); }
        Player d("z");
        CHECK(SaveManager::load(d, path) && d.quests().dayKey() == -1, "file cu hoan toan van nap duoc");

        // khoi quests hong -> bo qua, khong lam hong ca file save
        { std::ofstream out(path, std::ios::trunc); out << all.substr(0, qpos) << "quests 5\n99 1 0 0 0 0\n"; }
        Player e("w");
        CHECK(SaveManager::load(e, path) && e.quests().dayKey() == -1 && e.coins() == a.coins(), "khoi quests hong: bo qua, phan con lai van nap");
        fs::remove(path);
    }

    std::printf(g_fail ? "\n%d KIEM TRA THAT BAI\n" : "\nTAT CA DEU DAT\n", g_fail);
    return g_fail ? 1 : 0;
}
