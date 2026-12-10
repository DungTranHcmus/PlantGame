// Kiem thu vong choi tron ven (khong can Qt).
#include <cstdio>
#include <filesystem>
#include <fstream>
#include "../core/AuthManager.h"
#include "../core/GameManager.h"
#include "../core/PestEvent.h"
#include "../core/PlantFactory.h"
#include "../core/SaveManager.h"

using namespace pg;
namespace fs = std::filesystem;

static int g_fail = 0;
#define CHECK(cond, msg) do { \
    if (cond) std::printf("  [OK]   %s\n", msg); \
    else { std::printf("  [FAIL] %s  (dong %d)\n", msg, __LINE__); ++g_fail; } } while (0)

// Bam don gian CHI DE TEST. Ban that se dung SHA-256 + salt o tang ui/ (QCryptographicHash).
class TestHasher : public PasswordHasher {
public:
    std::string hash(const std::string& pw, const std::string& salt) const override {
        unsigned long long h = 1469598103934665603ULL;
        for (unsigned char c : salt + pw) { h ^= c; h *= 1099511628211ULL; }
        return std::to_string(h);
    }
    std::string makeSalt() const override { return "salt" + std::to_string(++counter_); }
private:
    mutable int counter_ = 0;
};

int main() {
    std::printf("== T1: vong choi co ban (trong, cham, thu hoach) ==\n");
    {
        Player p("anna");
        CHECK(p.coins() == 100 && p.inventory().has("pot_default"), "khoi dau: 100 coins, co chau mac dinh");
        p.inventory().add("seed_radish", 2);
        CHECK(p.plantSeed(0, "radish"), "trong cu cai vao slot 0");
        CHECK(!p.plantSeed(0, "radish"), "slot da co cay thi khong trong them");
        CHECK(!p.plantSeed(1, "radish"), "slot 2 chua mo khoa");
        CHECK(p.inventory().count("seed_radish") == 1, "chi tieu hat khi trong thanh cong");
        CHECK(!p.harvest(0).success, "chua chin thi khong thu hoach");
        p.garden().advanceAll(15);
        HarvestResult r = p.harvest(0);
        CHECK(r.success && p.coins() == 125 && p.progress().xp == 5, "thu hoach: +25 coins, +5 XP");
        CHECK(p.garden().slot(0).empty(), "Crop: slot tro lai trong");
        CHECK(p.waterSlot(0) == false, "slot trong thi khong tuoi duoc");
    }

    std::printf("== T2: level ==\n");
    {
        Progress pr;
        auto rewards = LevelSystem::addXp(pr, 1000000);
        CHECK(pr.level == cfg::kMaxLevel && pr.xp == 0, "dung tran o level 100");
        CHECK(rewards.size() == 99, "99 phan thuong tu level 2 den 100");
        CHECK(LevelSystem::itemForLevel(5) == "fertilizer" && LevelSystem::itemForLevel(10) == "seed_pumpkin" &&
              LevelSystem::itemForLevel(7).empty(), "qua tang moi 5 level");
        Player p("bob");
        int before = p.coins();
        p.addXp(100);
        CHECK(p.progress().level == 3 && p.progress().xp == 25, "100 XP: level 3, du 25 XP");
        CHECK(p.coins() == before + 20 + 30, "thuong coins level 2 va level 3");
        Player q("carl");
        q.addXp(35 + 40 + 45 + 50);   // du de len level 5
        CHECK(q.progress().level == 5 && q.inventory().count("fertilizer") == 1, "len level 5 nhan 1 phan bon");
    }

    std::printf("== T3: Shop ==\n");
    {
        Shop shop;
        Player p("dan");
        CHECK(shop.buy(p, "seed_radish", 3) == BuyResult::Ok && p.coins() == 70, "mua 3 hat cu cai (30 coins)");
        CHECK(p.inventory().count("seed_radish") == 3, "hat vao tui do");
        CHECK(shop.buy(p, "seed_pumpkin") == BuyResult::LevelTooLow, "bi ngo yeu cau level 12");
        CHECK(shop.buy(p, "fertilizer", 100) == BuyResult::NotEnoughCoins, "khong du tien");
        CHECK(shop.buy(p, "pot_bunny") == BuyResult::Ok, "mua chau bunny");
        CHECK(shop.buy(p, "pot_bunny") == BuyResult::AlreadyOwned, "khong mua trung do trang tri");
        CHECK(shop.buy(p, "khongco") == BuyResult::NotFound, "id sai");
        CHECK(p.equipPot(0, "pot_bunny") && p.garden().slot(0).potSkinId() == "pot_bunny", "gan chau da so huu");
        CHECK(!p.equipPot(0, "pot_hollow"), "khong gan duoc do chua so huu");
        CHECK(!shop.list(ItemType::Seed).empty() && shop.list(ItemType::Seed).size() == speciesCatalog().size(), "Shop co dung so loai hat cua catalog");
    }

    std::printf("== T4: mo khoa slot ==\n");
    {
        Player p("eve");
        p.setCoins(1000);
        CHECK(p.garden().nextSlotPrice() == 200, "slot 2 gia 200");
        CHECK(p.buyNextSlot() && p.buyNextSlot(), "mua duoc slot 2 va 3 (200 + 400)");
        CHECK(p.garden().unlockedCount() == 3 && p.coins() == 400, "con 3 slot, 400 coins");
        CHECK(!p.buyNextSlot() && p.garden().nextSlotPrice() == 800, "slot 4 gia 800, khong du tien");
        p.addCoins(5000);
        CHECK(p.buyNextSlot() && p.buyNextSlot(), "mua slot 4 va 5");
        CHECK(p.garden().unlockedCount() == 5 && !p.buyNextSlot() && p.garden().nextSlotPrice() == 0, "toi da 5 slot");
    }

    std::printf("== T5: phan bon va sau qua Player ==\n");
    {
        Player p("fay");
        p.inventory().add("seed_tomato");
        p.plantSeed(0, "tomato");
        CHECK(!p.useFertilizer(0), "khong co phan bon thi khong bon duoc");
        p.inventory().add("fertilizer", 4);
        CHECK(p.useFertilizer(0) && p.useFertilizer(0) && p.useFertilizer(0), "bon 3 lan an toan");
        CHECK(p.garden().slot(0).plant()->wouldDieIfFertilized(), "UI duoc bao truoc lan thu 4");
        p.useFertilizer(0);
        CHECK(p.garden().slot(0).plant()->isWithered(), "lan thu 4: cay chet");
        CHECK(!p.harvest(0).success && p.shovel(0) && p.garden().slot(0).empty(), "xuc cay chet de trong slot");

        p.inventory().add("seed_tomato");
        p.plantSeed(0, "tomato");
        p.garden().slot(0).plant()->addPests(2);
        int xp0 = p.progress().xp;
        CHECK(p.removePest(0, 0) && p.progress().xp == xp0 + 2, "go sau: +2 XP");
        CHECK(!p.removePest(0, 9), "chi so sau sai");
    }

    std::printf("== T6: su kien sau khi vao lai ==\n");
    {
        std::mt19937 rng(12345);
        auto makeGarden = [] { auto g = std::make_unique<Garden>(); g->slot(0).plantSeed(PlantFactory::create("tomato")); return g; };
        CHECK(PestEvent::onLogin(*makeGarden(), 10, rng) == 0, "vang 10 phut: khong co sau");
        int affected = 0; bool sizeOk = true;
        for (int i = 0; i < 300; ++i) {
            auto g = makeGarden();
            PestEvent::onLogin(*g, 120, rng);
            size_t n = g->slot(0).plant()->pests().size();
            if (n > 0) { ++affected; if (n != 2) sizeOk = false; }
        }
        CHECK(affected > 90 && affected < 150, "khoang 40% cay bi sau (300 lan thu)");
        CHECK(sizeOk, "vang 2 gio: moi cay bi 2 con");
        bool capOk = true;
        for (int i = 0; i < 100; ++i) {
            auto g = makeGarden();
            PestEvent::onLogin(*g, 60 * 24, rng);
            if (g->slot(0).plant()->pests().size() > 5) capOk = false;
        }
        CHECK(capOk, "khong qua 5 con");
    }

    std::printf("== T7: phien choi va offline ==\n");
    {
        Player p("gus");
        p.inventory().add("seed_tomato");
        p.plantSeed(0, "tomato");
        Timestamp now = Clock::nowSeconds();
        p.setLastLogout(now - 10 * 3600);   // vang 10 gio
        GameManager::instance().startSession(p, now);
        Plant* plant = p.garden().slot(0).plant();
        CHECK(!plant->isWithered(), "vang 10 gio: cay khong chet");
        CHECK(plant->isMature(), "cay van lon khi offline (toi da 8 gio, cham 50%)");
        GameManager::instance().endSession(now + 5);
        CHECK(p.lastLogout() == now + 5, "luu moc thoat game");
        GameManager::instance().tick();
        CHECK(true, "tick chay khong loi");
    }

    std::printf("== T8: luu / doc ==\n");
    {
        const std::string path = (fs::temp_directory_path() / "pg_test_save.txt").string();
        Player p("hana");
        p.setCoins(777); p.addXp(60);
        p.inventory().add("seed_carrot", 3); p.inventory().add("fertilizer", 2); p.inventory().add("pot_bunny");
        p.setCoins(5000); p.buyNextSlot(); p.setCoins(777);
        p.inventory().add("seed_tomato"); p.inventory().add("seed_radish");
        p.plantSeed(0, "tomato"); p.plantSeed(1, "radish");
        p.equipPot(0, "pot_bunny");
        p.garden().slot(0).plant()->advance(20);
        p.garden().slot(0).plant()->fertilize();
        p.garden().slot(1).plant()->addPests(2);
        p.setLastLogout(123456789);

        CHECK(SaveManager::save(p, path), "luu file thanh cong");
        Player q("trong");
        CHECK(SaveManager::load(q, path), "doc file thanh cong");
        CHECK(q.username() == "hana" && q.coins() == 777 && q.progress().level == p.progress().level &&
              q.progress().xp == p.progress().xp, "ten, coins, level, XP giong het");
        CHECK(q.inventory().count("seed_carrot") == 3 && q.inventory().count("pot_bunny") == 1 &&
              q.inventory().count("pot_default") == 1, "tui do giong het");
        CHECK(q.garden().unlockedCount() == 2 && q.lastLogout() == 123456789, "so slot va moc thoat giong het");
        CHECK(q.garden().slot(0).potSkinId() == "pot_bunny" && q.garden().slot(1).potSkinId() == "pot_default", "chau tung slot giong het");
        const Plant* a = p.garden().slot(0).plant(); const Plant* b = q.garden().slot(0).plant();
        CHECK(a && b && a->water() == b->water() && a->nutrient() == b->nutrient() &&
              a->growthProgress() == b->growthProgress() && a->wouldDieIfFertilized() == b->wouldDieIfFertilized(), "cay 0 giong het (ke ca lich su bon)");
        CHECK(q.garden().slot(1).plant()->pests().size() == 2 &&
              q.garden().slot(1).plant()->kind() == PlantKind::Crop, "cay 1: dung lop, con nguyen 2 con sau");
        CHECK(!SaveManager::load(q, (fs::temp_directory_path() / "khong_ton_tai.txt").string()), "file khong ton tai: false");
        { std::ofstream bad(path, std::ios::trunc); bad << "PLANTGAME_SAVE 1\nusername x\ncoins"; }
        CHECK(!SaveManager::load(q, path) && q.username() == "hana", "file hong: false va Player khong bi pha");
        fs::remove(path);
    }

    std::printf("== T9: tai khoan ==\n");
    {
        const fs::path dir = fs::temp_directory_path() / "pg_test_accounts";
        fs::remove_all(dir);
        TestHasher h;
        AuthManager auth(h, dir.string());
        CHECK(auth.registerUser("anna_01", "matkhau1") == AuthResult::Ok, "dang ky thanh cong");
        CHECK(auth.registerUser("anna_01", "khac1234") == AuthResult::UsernameTaken, "trung ten");
        CHECK(auth.registerUser("ab", "matkhau1") == AuthResult::InvalidInput, "ten qua ngan");
        CHECK(auth.registerUser("an na", "matkhau1") == AuthResult::InvalidInput, "ten co dau cach");
        CHECK(auth.registerUser("bobby", "123") == AuthResult::InvalidInput, "mat khau qua ngan");
        CHECK(auth.login("anna_01", "matkhau1") == AuthResult::Ok, "dang nhap dung");
        CHECK(auth.login("anna_01", "saimk") == AuthResult::WrongPassword, "sai mat khau");
        CHECK(auth.login("nguoila", "matkhau1") == AuthResult::UserNotFound, "khong co tai khoan");
        CHECK(auth.changePassword("anna_01", "sai_cu", "moi12345") == AuthResult::WrongPassword, "doi mat khau: sai mat khau cu");
        CHECK(auth.changePassword("anna_01", "matkhau1", "moi12345") == AuthResult::Ok, "doi mat khau thanh cong");
        CHECK(auth.login("anna_01", "moi12345") == AuthResult::Ok && auth.login("anna_01", "matkhau1") == AuthResult::WrongPassword,
              "mat khau moi dung, mat khau cu het hieu luc");
        std::ifstream f(dir / "anna_01.acc"); std::string content((std::istreambuf_iterator<char>(f)), {});
        CHECK(content.find("moi12345") == std::string::npos, "file khong luu mat khau goc");
        fs::remove_all(dir);
    }

    std::printf("== T10: phan thuong cho UI (takeRewards) ==\n");
    {
        Player p("kim");
        p.addXp(35);   // du de len level 2
        std::vector<LevelReward> r = p.takeRewards();
        CHECK(r.size() == 1 && r[0].level == 2, "len level 2: co 1 phan thuong de UI bao");
        CHECK(p.takeRewards().empty(), "lay xong thi het, khong bao hai lan");

        Player q("lan");
        q.inventory().add("seed_radish");
        q.plantSeed(0, "radish");
        q.garden().advanceAll(15);                     // cu cai chin sau 15 phut
        HarvestResult h = q.harvest(0);
        CHECK(h.success && q.garden().slot(0).empty(), "harvest qua Player: thu duoc va slot trong lai");
        CHECK(q.takeRewards().empty(), "thu hoach 5 XP chua du len level: khong co phan thuong");
    }

    std::printf("\n%s (%d that bai)\n", g_fail == 0 ? "TAT CA DAT" : "CO LOI", g_fail);
    return g_fail == 0 ? 0 : 1;
}
