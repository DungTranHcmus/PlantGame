// Kiem thu Index (album suu tam cay) - khong can Qt.
#include <cstdio>
#include <filesystem>
#include <fstream>
#include "../core/Collection.h"
#include "../core/Player.h"
#include "../core/SaveManager.h"

using namespace pg;
namespace fs = std::filesystem;

static int g_fail = 0;
#define CHECK(cond, msg) do { \
    if (cond) std::printf("  [OK]   %s\n", msg); \
    else { std::printf("  [FAIL] %s  (dong %d)\n", msg, __LINE__); ++g_fail; } } while (0)

int main() {
    std::printf("== T1: Collection co ban ==\n");
    {
        Collection c;
        CHECK(c.stateOf("radish") == DiscoverState::Unknown, "ban dau chua gap loai nao");
        CHECK(c.completedCount() == 0 && c.discoveredCount() == 0, "dem = 0");
        c.recordPlanted("radish");
        CHECK(c.stateOf("radish") == DiscoverState::Planted && c.planted("radish") == 1, "trong 1 lan -> Planted");
        c.recordHarvested("radish");
        CHECK(c.stateOf("radish") == DiscoverState::Harvested && c.harvested("radish") == 1, "thu hoach -> Harvested");
        c.recordHarvested("tomato");
        CHECK(c.stateOf("tomato") == DiscoverState::Harvested && c.planted("tomato") == 1, "thu hoach ma chua ghi trong: tu tinh la da trong");
        CHECK(c.completedCount() == 2 && c.discoveredCount() == 2, "dem 2 loai");
        c.recordPlanted("");
        CHECK(c.all().size() == 2, "id rong bi bo qua");
        c.recordPlanted("loai_khong_ton_tai");
        CHECK(c.completedCount() == 2 && c.discoveredCount() == 2, "loai ngoai catalog khong tinh vao ti le");
        CHECK(Collection::totalSpecies() == static_cast<int>(speciesCatalog().size()), "tong = so loai trong catalog");
    }

    std::printf("== T2: Player ghi vao album (trong + thu hoach) ==\n");
    {
        Player p("tester");
        p.inventory().add("seed_radish", 2);
        CHECK(!p.plantSeed(1, "radish"), "slot chua mo khoa: trong that bai");
        CHECK(p.collection().stateOf("radish") == DiscoverState::Unknown, "trong that bai khong ghi album");
        CHECK(p.plantSeed(0, "radish"), "trong cu cai");
        CHECK(p.collection().stateOf("radish") == DiscoverState::Planted, "album: Planted");
        CHECK(!p.harvest(0).success, "chua chin: khong thu hoach");
        CHECK(p.collection().harvested("radish") == 0, "thu hoach that bai khong ghi album");
        p.garden().advanceAll(15);
        CHECK(p.harvest(0).success, "thu hoach cu cai");
        CHECK(p.collection().stateOf("radish") == DiscoverState::Harvested && p.collection().harvested("radish") == 1,
              "album: Harvested (slot da don van ghi dung loai)");
        CHECK(p.plantSeed(0, "radish"), "trong lai");
        CHECK(p.collection().planted("radish") == 2, "dem so lan trong");
    }

    std::printf("== T3: cay an trai (thu nhieu lan) ==\n");
    {
        Player p("tester");
        p.inventory().add("seed_tomato", 1);
        CHECK(p.plantSeed(0, "tomato"), "trong ca chua");
        p.garden().advanceAll(200);
        const bool first = p.harvest(0).success;
        CHECK(first && p.collection().harvested("tomato") == 1, "thu hoach lan 1");
        p.garden().advanceAll(200);
        const bool second = p.harvest(0).success;
        CHECK(!second || p.collection().harvested("tomato") == 2, "moi lan thu hoach thanh cong deu duoc dem");
    }

    std::printf("== T4: luu / nap save ==\n");
    {
        const std::string path = (fs::temp_directory_path() / "pg_collection_test.txt").string();
        Player p("tester");
        p.collection().recordPlanted("carrot");
        p.collection().recordPlanted("carrot");
        p.collection().recordHarvested("carrot");
        p.collection().recordPlanted("pumpkin");
        CHECK(SaveManager::save(p, path), "luu file");
        Player q("other");
        CHECK(SaveManager::load(q, path), "nap file");
        CHECK(q.collection().planted("carrot") == 2 && q.collection().harvested("carrot") == 1, "carrot giong het");
        CHECK(q.collection().stateOf("pumpkin") == DiscoverState::Planted, "pumpkin: Planted");
        CHECK(q.collection().stateOf("radish") == DiscoverState::Unknown, "loai khac: Unknown");
        CHECK(q.quests().all().size() == 3 && q.coins() == p.coins(), "cac khoi khac (quests, coins) van nap dung");
        fs::remove(path);
    }

    std::printf("== T5: save cu (khong co khoi collection) ==\n");
    {
        const std::string path = (fs::temp_directory_path() / "pg_collection_old.txt").string();
        Player p("old");
        p.inventory().add("seed_radish", 1);
        p.plantSeed(0, "radish");
        p.collection().recordHarvested("carrot");
        SaveManager::save(p, path);
        // bo khoi "collection ..." ra khoi file de gia lap save cu
        std::string content, line;
        {
            std::ifstream in(path);
            bool skip = false;
            while (std::getline(in, line)) {
                if (line.rfind("collection ", 0) == 0) { skip = true; continue; }
                if (skip) continue;               // khoi nay nam cuoi file
                content += line + "\n";
            }
        }
        { std::ofstream out(path, std::ios::trunc); out << content; }
        Player q("x");
        q.collection().recordHarvested("pumpkin");
        CHECK(SaveManager::load(q, path), "nap duoc save cu");
        CHECK(q.collection().stateOf("pumpkin") == DiscoverState::Unknown, "album duoc dat lai (khong giu du lieu nguoi choi truoc)");
        CHECK(q.collection().stateOf("carrot") == DiscoverState::Unknown, "save cu khong co album: carrot chua tinh");
        CHECK(q.collection().stateOf("radish") == DiscoverState::Planted, "cay dang o trong vuon duoc danh dau Planted");
        fs::remove(path);
    }

    std::printf("== T6: khoi collection bi hong thi bo qua ==\n");
    {
        const std::string path = (fs::temp_directory_path() / "pg_collection_bad.txt").string();
        Player p("bad");
        p.collection().recordHarvested("carrot");
        SaveManager::save(p, path);
        { std::ofstream out(path, std::ios::app); out << "carrot\n"; }   // lam hong: thieu so
        std::string content, line;
        {   // cat file o dong "collection 1" va ghi them 1 dong sai
            std::ifstream in(path);
            while (std::getline(in, line)) { content += line + "\n"; if (line.rfind("collection ", 0) == 0) break; }
            content += "carrot abc 1\n";
        }
        { std::ofstream out(path, std::ios::trunc); out << content; }
        Player q("x");
        CHECK(SaveManager::load(q, path), "khoi hong khong lam hong ca file save");
        CHECK(q.collection().stateOf("carrot") == DiscoverState::Unknown, "album rong khi khoi hong");
        fs::remove(path);
    }

    std::printf("\n%s (%d loi)\n", g_fail == 0 ? "TAT CA DAT" : "CO LOI", g_fail);
    return g_fail == 0 ? 0 : 1;
}
