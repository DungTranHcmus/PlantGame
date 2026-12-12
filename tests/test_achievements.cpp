// Kiem thu thanh tich (khong can Qt).
#include <cstdio>
#include <filesystem>
#include <fstream>
#include "../core/Achievements.h"
#include "../core/Player.h"
#include "../core/SaveManager.h"

using namespace pg;
namespace fs = std::filesystem;

static int g_fail = 0;
#define CHECK(cond, msg) do { \
    if (cond) std::printf("  [OK]   %s\n", msg); \
    else { std::printf("  [FAIL] %s  (dong %d)\n", msg, __LINE__); ++g_fail; } } while (0)

static int indexOf(const char* id) {
    const auto& d = achievementDefs();
    for (int i = 0; i < static_cast<int>(d.size()); ++i)
        if (std::string(d[static_cast<std::size_t>(i)].id) == id) return i;
    return -1;
}

int main() {
    std::printf("== T1: bang thanh tich hop le ==\n");
    {
        bool ok = !achievementDefs().empty(), uniq = true;
        for (std::size_t i = 0; i < achievementDefs().size(); ++i) {
            const AchievementDef& d = achievementDefs()[i];
            ok = ok && d.target >= 1 && d.rewardCoins >= 0 && d.rewardXp >= 0 && d.value != nullptr;
            for (std::size_t j = i + 1; j < achievementDefs().size(); ++j)
                uniq = uniq && std::string(d.id) != achievementDefs()[j].id;
        }
        CHECK(ok, "moi thanh tich co target >= 1, thuong >= 0, co ham tien do");
        CHECK(uniq, "id khong trung nhau");
    }

    std::printf("== T2: chua dat -> khong bao, khong nhan duoc ==\n");
    {
        Player p("t");
        const int gt = indexOf("green_thumb");
        CHECK(!p.achievementDone(gt), "level 1 chua dat Green Thumb");
        CHECK(p.takeNewAchievements().empty(), "khong co thanh tich moi");
        QuestReward r;
        CHECK(!p.claimAchievement(gt, r), "chua dat thi claim that bai");
        CHECK(p.claimableAchievements() == 0, "claimable = 0");
        CHECK(p.achievementProgress(gt) == 1, "tien do = level hien tai");
    }

    std::printf("== T3: dat target -> bao dung 1 lan, nhan thuong dung 1 lan ==\n");
    {
        Player p("t");
        const int gt = indexOf("green_thumb");
        p.progress().level = 5;
        CHECK(p.achievementDone(gt) && p.achievementClaimable(gt), "level 5 -> Green Thumb claimable");
        std::vector<int> fresh = p.takeNewAchievements();
        CHECK(fresh.size() == 1 && fresh[0] == gt, "bao dung 1 thanh tich: Green Thumb");
        CHECK(p.takeNewAchievements().empty(), "goi lai khong bao nua");
        CHECK(p.claimableAchievements() == 1, "van con cho nhan thuong sau khi da bao");

        const int coins0 = p.coins();
        QuestReward r;
        CHECK(p.claimAchievement(gt, r), "claim thanh cong");
        CHECK(r.coins == achievementDefs()[static_cast<std::size_t>(gt)].rewardCoins, "tra ve dung coins");
        CHECK(p.coins() == coins0 + r.coins, "coins duoc cong vao Player");
        CHECK(p.achievementClaimed(gt) && !p.achievementClaimable(gt), "danh dau da nhan");
        CHECK(!p.claimAchievement(gt, r), "nhan lan 2 that bai (chong nhan doi)");
        CHECK(p.coins() == coins0 + r.coins, "coins khong bi cong lan 2");
        CHECK(p.claimableAchievements() == 0, "claimable = 0");
        CHECK(p.takeNewAchievements().empty(), "nhan roi khong bao lai");
    }

    std::printf("== T4: nhan XP co the len level va mo khoa thanh tich khac ==\n");
    {
        Player p("t");
        p.progress().level = 4;
        p.progress().xp = 0;
        // Tao thanh tich khac dat nguong: bat 10 sau -> Bug Catcher
        p.setBugsCaught(10);
        const int bc = indexOf("bug_catcher");
        CHECK(p.takeNewAchievements().size() == 1, "Bug Catcher duoc bao");
        QuestReward r;
        CHECK(p.claimAchievement(bc, r) && r.xp > 0, "nhan Bug Catcher co XP");
        CHECK(!p.achievementClaimed(indexOf("bug_hunter")), "Bug Hunter chua dat nen chua nhan");
    }

    std::printf("== T5: nhieu thanh tich dat cung luc ==\n");
    {
        Player p("t");
        p.progress().level = 10;
        const std::vector<int> fresh = p.takeNewAchievements();
        CHECK(fresh.size() == 2, "level 10 -> Green Thumb + Master Gardener cung duoc bao");
        CHECK(p.claimableAchievements() == 2, "2 thanh tich cho nhan");
    }

    std::printf("== T6: luu / nap giu nguyen trang thai ==\n");
    {
        const std::string path = (fs::temp_directory_path() / "pg_ach_test.sav").string();
        Player a("t");
        a.progress().level = 10;
        a.takeNewAchievements();
        QuestReward r;
        a.claimAchievement(indexOf("green_thumb"), r);
        CHECK(SaveManager::save(a, path), "luu file");

        Player b("t");
        CHECK(SaveManager::load(b, path), "nap file");
        const int gt = indexOf("green_thumb"), mg = indexOf("master_gardener");
        CHECK(b.achievementClaimed(gt), "Green Thumb van la da nhan");
        CHECK(!b.achievementClaimed(mg), "Master Gardener van chua nhan");
        CHECK(b.takeNewAchievements().empty(), "da bao roi thi nap lai khong bao lai");
        CHECK(b.claimableAchievements() == 1, "van con 1 thanh tich cho nhan");
        fs::remove(path);
    }

    std::printf("== T7: file save cu (khong co khoi achievements) van nap duoc ==\n");
    {
        const std::string path = (fs::temp_directory_path() / "pg_ach_old.sav").string();
        Player a("t");
        a.progress().level = 6;
        SaveManager::save(a, path);
        // Bo khoi achievements khoi file de mo phong file cu
        std::ifstream in(path);
        std::string all((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        in.close();
        const std::size_t pos = all.find("achievements ");
        const std::size_t end = all.find("collection ");
        if (pos != std::string::npos && end != std::string::npos) all.erase(pos, end - pos);
        std::ofstream(path, std::ios::trunc) << all;

        Player b("t");
        CHECK(SaveManager::load(b, path), "nap file cu thanh cong");
        CHECK(b.takeNewAchievements().size() == 1, "thanh tich da dat trong file cu duoc bao 1 lan khi vao game");
        fs::remove(path);
    }

    std::printf(g_fail ? "\n%d LOI\n" : "\nTAT CA DAT\n", g_fail);
    return g_fail ? 1 : 0;
}
