// Kiem thu danh muc cay (catalog) + mo khoa o Shop. Khong can Qt.
// Chay tu THU MUC GOC cua project de kiem tra du file anh: species_test (neu khong thay thu muc assets thi bo qua phan do).
#include <cstdio>
#include <filesystem>
#include <set>
#include <string>
#include "../core/PlantFactory.h"
#include "../core/Shop.h"

using namespace pg;
namespace fs = std::filesystem;

static int g_fail = 0;
#define CHECK(cond, msg) do { \
    if (cond) std::printf("  [OK]   %s\n", msg); \
    else { std::printf("  [FAIL] %s  (dong %d)\n", msg, __LINE__); ++g_fail; } } while (0)

static void careAdvance(Plant& p, int minutes) {            // tuoi khi khat de cay khong heo
    for (int i = 0; i < minutes; ++i) {
        p.advance(1.0);
        if (p.water() < 50) p.waterPlant();
    }
}

int main() {
    const auto& cat = speciesCatalog();

    std::printf("== T1: du lieu catalog hop le ==\n");
    {
        std::set<std::string> ids;
        bool unique = true, fieldsOk = true, ftOk = true, cropOk = true;
        for (const SpeciesInfo& s : cat) {
            unique = unique && ids.insert(s.id).second;
            fieldsOk = fieldsOk && !s.displayName.empty() && !s.assetDir.empty() && s.seedPrice > 0 && s.growMinutes > 0
                       && s.frameCount >= 2 && s.harvestXp >= 0;
            if (s.kind == PlantKind::FruitTree)
                ftOk = ftOk && s.regrowMinutes > 0 && s.postHarvestFrame >= 0 && s.postHarvestFrame <= s.frameCount - 2 && s.basePrice > 0;
            if (s.kind == PlantKind::Crop)
                cropOk = cropOk && s.basePrice > s.seedPrice;                       // luon co lai
        }
        CHECK(cat.size() == 29, "tong 29 loai cay (14 cu + 15 moi)");
        CHECK(unique, "id khong trung nhau");
        CHECK(fieldsOk, "ten, thu muc anh, gia hat, thoi gian lon, so khung hinh deu hop le");
        CHECK(ftOk, "cay an trai: co thoi gian moc lai va khung 'sau khi hai' nam trong khoang hop le");
        CHECK(cropOk, "cay thu 1 lan: gia ban luon cao hon gia hat");
    }

    std::printf("== T2: moi loai cay deu lon, chin, thu hoach duoc ==\n");
    {
        bool created = true, kindOk = true, mature = true, frameOk = true, harvest = true, notEarly = true;
        for (const SpeciesInfo& s : cat) {
            auto p = PlantFactory::create(s.id);
            if (!p) { created = false; continue; }
            kindOk = kindOk && p->kind() == s.kind;
            careAdvance(*p, static_cast<int>(s.growMinutes) - 2);
            notEarly = notEarly && !p->isMature();
            careAdvance(*p, 4);
            mature = mature && p->isMature();
            frameOk = frameOk && p->frameIndex() == s.frameCount - 1;
            HarvestResult r = p->harvest();
            harvest = harvest && r.success && r.coins == s.basePrice && r.xp == s.harvestXp;
            if (s.kind == PlantKind::FruitTree) {                                    // hai xong: hien khung postHarvest, roi moc lai
                frameOk = frameOk && p->frameIndex() == s.postHarvestFrame;
                careAdvance(*p, static_cast<int>(s.regrowMinutes) + 2);
                frameOk = frameOk && p->frameIndex() == s.frameCount - 1;
            }
        }
        CHECK(created, "PlantFactory tao duoc ca 29 loai");
        CHECK(kindOk, "kind() cua doi tuong khop voi catalog");
        CHECK(notEarly, "chua chin truoc thoi gian lon");
        CHECK(mature, "chin dung luc (growMinutes)");
        CHECK(frameOk, "khung cuoi khi chin; cay an trai: khung postHarvest sau khi hai, moc lai thi ve khung cuoi");
        CHECK(harvest, "thu hoach dung gia ban va XP theo catalog");
    }

    std::printf("== T3: Shop co hat cho moi loai, cap mo khoa hop ly ==\n");
    {
        Shop shop;
        bool all = true, levelOk = true, ordered = true;
        int lastLevelByTier = 0;
        for (const SpeciesInfo& s : cat) {
            const Item* it = shop.find("seed_" + s.id);
            if (!it) { all = false; continue; }
            levelOk = levelOk && it->unlockLevel() >= 1 && it->unlockLevel() <= cfg::kMaxLevel && it->price() == s.seedPrice;
        }
        // nhom hoa (gia ban cao nhat): cap mo khoa tang dan theo thu tu trong catalog
        for (const SpeciesInfo& s : cat) {
            if (s.basePrice < 380 || s.kind != PlantKind::Crop) continue;
            const int lv = shop.find("seed_" + s.id)->unlockLevel();
            if (s.id == "watermelon" || s.id == "beet") continue;                 // rau cu gia cao nhung mo khoa som hon hoa dau tien
            ordered = ordered && lv > lastLevelByTier;
            lastLevelByTier = lv;
        }
        CHECK(all, "moi loai cay co hat giong 'seed_<id>' trong Shop");
        CHECK(levelOk, "cap mo khoa trong [1, kMaxLevel], gia hat khop catalog");
        CHECK(ordered, "cac loai hoa mo khoa theo thu tu tang dan");
        CHECK(shop.find("seed_radish")->unlockLevel() == 1 && shop.find("seed_carrot")->unlockLevel() == 2 &&
              shop.find("seed_daffodil")->unlockLevel() == 24, "cap mo khoa cua cay cu khong doi");
        CHECK(shop.find("seed_orchid")->unlockLevel() == 36 && shop.find("seed_salad")->unlockLevel() == 5, "cap mo khoa cua cay moi dung bang");
    }

    std::printf("== T4: du file anh cho tung khung hinh (can chay tu thu muc goc project) ==\n");
    {
        if (!fs::exists("assets/growing_plants")) {
            std::printf("  [SKIP] khong thay thu muc assets/growing_plants (chay lai tu thu muc goc project de kiem tra)\n");
        } else {
            int missing = 0;
            for (const SpeciesInfo& s : cat)
                for (int f = 0; f < s.frameCount; ++f) {
                    const std::string path = "assets/growing_plants/" + s.assetDir + "/" + s.assetDir + "_" + std::to_string(f + 1) + ".png";
                    if (!fs::exists(path)) { std::printf("    thieu: %s\n", path.c_str()); ++missing; }
                }
            CHECK(missing == 0, "moi khung hinh khai bao trong catalog deu co file anh");
        }
    }

    std::printf(g_fail ? "\n%d KIEM TRA THAT BAI\n" : "\nTAT CA DEU DAT\n", g_fail);
    return g_fail ? 1 : 0;
}
