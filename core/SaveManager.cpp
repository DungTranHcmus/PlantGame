#include "SaveManager.h"
#include <algorithm>
#include <array>
#include <fstream>
#include <iomanip>
#include <map>
#include "PlantFactory.h"

namespace pg {
namespace {

std::string enc(const std::string& s) { return s.empty() ? "-" : s; }   // "-" = rong
std::string dec(const std::string& s) { return s == "-" ? "" : s; }

} // namespace

bool SaveManager::save(const Player& p, const std::string& path) {
    std::ofstream f(path, std::ios::trunc);
    if (!f) return false;
    f << std::setprecision(17);
    f << "PLANTGAME_SAVE 1\n";
    f << "username " << p.username() << "\n";
    f << "coins " << p.coins() << "\n";
    f << "level " << p.progress().level << "\n";
    f << "xp " << p.progress().xp << "\n";
    f << "unlocked " << p.garden().unlockedCount() << "\n";
    f << "background " << enc(p.backgroundId()) << "\n";
    f << "lastLogout " << p.lastLogout() << "\n";

    f << "inventory " << p.inventory().all().size() << "\n";
    for (const auto& [id, n] : p.inventory().all()) f << id << ' ' << n << "\n";

    f << "slots " << cfg::kMaxSlots << "\n";
    for (int i = 0; i < cfg::kMaxSlots; ++i) {
        const GardenSlot& s = p.garden().slot(i);
        f << "slot " << enc(s.potSkinId()) << " - " << (s.empty() ? 0 : 1) << "\n";   // "-" = truong decor cu, giu lai de file save cu van doc duoc
        if (s.empty()) continue;
        const PlantState st = s.plant()->state();
        f << st.speciesId << ' ' << st.water << ' ' << st.nutrient << ' ' << st.health << ' '
          << st.growthProgress << ' ' << static_cast<int>(st.stage) << ' '
          << st.minutesSinceFertilized << ' ' << st.minutesSincePestSpawn << ' '
          << st.auxTimer << ' ' << (st.auxFlag ? 1 : 0) << ' ' << st.recentFertilizeAges.size();
        for (double a : st.recentFertilizeAges) f << ' ' << a;
        f << ' ' << st.pests.size();
        for (const Pest& pe : st.pests) f << ' ' << pe.x << ' ' << pe.y;
        f << "\n";
    }
    f << "hunt " << p.huntReadyAt() << ' ' << p.bugsCaught() << "\n";   // them sau nay: file cu khong co dong nay
    f << "quests " << p.quests().dayKey() << "\n";
    for (const Quest& q : p.quests().all())
        f << static_cast<int>(q.type) << ' ' << q.target << ' ' << q.progress << ' '
          << q.rewardCoins << ' ' << q.rewardXp << ' ' << (q.claimed ? 1 : 0) << "\n";
    f << "achievements " << p.achievements().all().size() << "\n";         // id da_bao da_nhan
    for (const auto& [id, st] : p.achievements().all())
        f << id << ' ' << (st.announced ? 1 : 0) << ' ' << (st.claimed ? 1 : 0) << "\n";
    f << "collection " << p.collection().all().size() << "\n";            // Index: id da_trong da_thu_hoach
    for (const auto& [id, e] : p.collection().all()) f << id << ' ' << e.planted << ' ' << e.harvested << "\n";
    return f.good();
}

bool SaveManager::load(Player& p, const std::string& path) {
    std::ifstream f(path);
    if (!f) return false;

    std::string tag;
    int version = 0;
    if (!(f >> tag >> version) || tag != "PLANTGAME_SAVE" || version != 1) return false;

    auto expect = [&f](const char* key) { std::string k; return static_cast<bool>(f >> k) && k == key; };

    std::string username, background;
    int coins = 0, level = 1, xp = 0, unlocked = 1;
    Timestamp lastLogout = 0;
    if (!(expect("username")   && (f >> username))   || !(expect("coins")  && (f >> coins))  ||
        !(expect("level")      && (f >> level))      || !(expect("xp")     && (f >> xp))     ||
        !(expect("unlocked")   && (f >> unlocked))   || !(expect("background") && (f >> background)) ||
        !(expect("lastLogout") && (f >> lastLogout))) return false;
    if (unlocked < 1 || unlocked > cfg::kMaxSlots) return false;

    std::size_t invCount = 0;
    if (!(expect("inventory") && (f >> invCount))) return false;
    std::vector<std::pair<std::string, int>> inv(invCount);
    for (auto& [id, n] : inv) if (!(f >> id >> n)) return false;

    int slotCount = 0;
    if (!(expect("slots") && (f >> slotCount)) || slotCount != cfg::kMaxSlots) return false;

    struct SlotData { std::string pot, legacyDecor; bool hasPlant = false; PlantState st; };
    std::vector<SlotData> slots(slotCount);
    for (SlotData& sd : slots) {
        int has = 0;
        if (!expect("slot") || !(f >> sd.pot >> sd.legacyDecor >> has)) return false;
        sd.hasPlant = has != 0;
        if (!sd.hasPlant) continue;
        int stage = 0, flag = 0;
        std::size_t nAges = 0, nPests = 0;
        PlantState& st = sd.st;
        if (!(f >> st.speciesId >> st.water >> st.nutrient >> st.health >> st.growthProgress >> stage
                >> st.minutesSinceFertilized >> st.minutesSincePestSpawn >> st.auxTimer >> flag >> nAges))
            return false;
        st.stage = static_cast<Stage>(stage);
        st.auxFlag = flag != 0;
        st.recentFertilizeAges.resize(nAges);
        for (double& a : st.recentFertilizeAges) if (!(f >> a)) return false;
        if (!(f >> nPests)) return false;
        st.pests.resize(nPests);
        for (Pest& pe : st.pests) if (!(f >> pe.x >> pe.y)) return false;
    }

    // Phan mo rong (tuy chon): file cu khong co thi giu mac dinh
    Timestamp huntReadyAt = 0;
    int bugsCaught = 0;
    int questDay = -1;
    std::array<Quest, DailyQuests::kCount> quests{};
    bool hasQuests = false;
    std::map<std::string, CollectionEntry> collection;
    std::map<std::string, AchievementState> achievements;
    std::string extra;
    while (f >> extra) {                            // cac khoi tuy chon, thu tu nao cung duoc
        if (extra == "hunt") {
            if (!(f >> huntReadyAt >> bugsCaught)) { huntReadyAt = 0; bugsCaught = 0; break; }
        } else if (extra == "quests") {
            std::array<Quest, DailyQuests::kCount> tmp{};
            bool ok = static_cast<bool>(f >> questDay);
            for (Quest& q : tmp) {
                int type = 0, claimed = 0;
                ok = ok && static_cast<bool>(f >> type >> q.target >> q.progress >> q.rewardCoins >> q.rewardXp >> claimed);
                if (!ok) break;
                if (type < 0 || type > static_cast<int>(QuestType::EarnCoins) || q.target < 1 ||
                    q.progress < 0 || q.rewardCoins < 0 || q.rewardXp < 0) { ok = false; break; }
                q.type = static_cast<QuestType>(type);
                q.progress = std::min(q.progress, q.target);
                q.claimed = claimed != 0;
            }
            if (!ok) break;                         // khoi hong: bo qua, vao game se sinh nhiem vu moi
            quests = tmp;
            hasQuests = true;
        } else if (extra == "achievements") {
            std::size_t n = 0;
            std::map<std::string, AchievementState> tmp;
            bool ok = static_cast<bool>(f >> n) && n <= 1000;
            for (std::size_t i = 0; ok && i < n; ++i) {
                std::string id;
                int announced = 0, claimed = 0;
                ok = static_cast<bool>(f >> id >> announced >> claimed);
                if (ok) tmp[id] = AchievementState{announced != 0 || claimed != 0, claimed != 0};
            }
            if (!ok) break;                         // khoi hong: bo qua, thanh tich se duoc bao lai 1 lan
            achievements = std::move(tmp);
        } else if (extra == "collection") {
            std::size_t n = 0;
            std::map<std::string, CollectionEntry> tmp;
            bool ok = static_cast<bool>(f >> n) && n <= 1000;
            for (std::size_t i = 0; ok && i < n; ++i) {
                std::string id;
                CollectionEntry e;
                ok = static_cast<bool>(f >> id >> e.planted >> e.harvested) && e.planted >= 0 && e.harvested >= 0;
                if (ok) tmp[id] = e;
            }
            if (!ok) break;                         // khoi hong: bo qua, album bat dau lai tu cay dang trong
            collection = std::move(tmp);
        } else {
            break;                                  // khong nhan ra: dung doc
        }
    }

    // Moi thu doc duoc -> moi ap dung vao Player (khong de Player o trang thai nua voi)
    p.setUsername(username);
    p.setCoins(coins);
    p.progress().level = level;
    p.progress().xp = xp;
    p.setBackground(dec(background));
    p.setLastLogout(lastLogout);
    p.setHuntReadyAt(huntReadyAt);
    p.setBugsCaught(bugsCaught);
    if (hasQuests) p.quests().restore(questDay, quests);
    else           p.quests() = DailyQuests();      // file cu: chua co nhiem vu, se sinh luc vao game
    p.achievements().restore(std::move(achievements));   // file cu: chua co -> thanh tich da dat se duoc bao khi vao game
    p.collection().restore(std::move(collection));  // file cu: album rong (duoi day se danh dau cay dang trong)
    p.inventory().clear();
    for (const auto& [id, n] : inv) p.inventory().add(id, n);
    p.garden().setUnlockedCount(unlocked);
    for (int i = 0; i < slotCount; ++i) {
        GardenSlot& s = p.garden().slot(i);
        s.clear();
        s.setPotSkin(dec(slots[i].pot));
        if (slots[i].hasPlant) {
            std::unique_ptr<Plant> plant = PlantFactory::fromState(slots[i].st);
            if (!plant) return false;
            p.collection().markSeen(slots[i].st.speciesId);   // cay dang trong thi it nhat la "da trong"
            s.plantSeed(std::move(plant));
        }
    }
    return true;
}

} // namespace pg
