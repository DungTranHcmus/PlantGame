// Kiem thu console cho Plant (khong can Qt). Chay: core_test
#include <cstdio>
#include <cstdlib>
#include "../core/PlantFactory.h"

using namespace pg;

static int g_fail = 0;
#define CHECK(cond, msg) do { \
    if (cond) std::printf("  [OK]   %s\n", msg); \
    else { std::printf("  [FAIL] %s  (dong %d)\n", msg, __LINE__); ++g_fail; } } while (0)

// tuoi cay moi 20 phut de khong khat
static void careAdvance(Plant& p, int minutes) {
    for (int i = 0; i < minutes; ++i) {
        p.advance(1.0);
        if (p.water() < 50) p.waterPlant();
    }
}

int main() {
    std::printf("== T1: Crop (cu cai) lon va thu hoach ==\n");
    {
        auto p = PlantFactory::create("radish");
        CHECK(p && p->kind() == PlantKind::Crop, "radish la Crop");
        int prev = -1; bool mono = true;
        for (int i = 0; i < 14; ++i) { p->advance(1.0); int f = p->frameIndex(); if (f < prev) mono = false; prev = f; }
        CHECK(mono, "frameIndex khong bao gio giam khi lon");
        CHECK(!p->isMature(), "chua chin sau 14 phut");
        CHECK(!p->harvest().success, "chua chin thi khong thu hoach duoc");
        p->advance(1.0);
        CHECK(p->isMature(), "chin sau 15 phut");
        CHECK(p->frameIndex() == p->species().frameCount - 1, "khung cuoi khi chin");
        HarvestResult r = p->harvest();
        CHECK(r.success && r.coins == 25 && r.slotFreed, "thu hoach: 25 coins, slot tro lai trong");
    }

    std::printf("== T2: bo mac nuoc -> heo ==\n");
    {
        auto p = PlantFactory::create("tomato");
        p->advance(120);
        CHECK(!p->isWithered() && p->health() < 100 && p->health() > 0, "sau 120 phut khat: con song nhung yeu");
        p->advance(140);
        CHECK(p->isWithered(), "sau 260 phut khat: heo");
    }

    std::printf("== T3: bon phan qua tay ==\n");
    {
        auto p = PlantFactory::create("pumpkin");
        CHECK(!p->wouldDieIfFertilized(), "lan 1: an toan");
        p->fertilize(); CHECK(!p->wouldDieIfFertilized(), "lan 2: an toan");
        p->fertilize(); CHECK(!p->wouldDieIfFertilized(), "lan 3: an toan");
        p->fertilize(); CHECK(p->wouldDieIfFertilized(), "lan 4: bao truoc se chet");
        double g = p->growthProgress();
        CHECK(g >= 14.9 && g <= 15.1, "3 lan bon rut ngan 15 phut thoi gian lon");
        p->fertilize();
        CHECK(p->isWithered(), "bon lan 4 trong 10 phut: cay chet");

        auto q = PlantFactory::create("pumpkin");
        q->fertilize(); q->fertilize(); q->fertilize();
        q->advance(11);
        CHECK(!q->wouldDieIfFertilized(), "sau 11 phut lich su bon duoc xoa");
    }

    std::printf("== T4: sau ==\n");
    {
        auto p = PlantFactory::create("tomato");
        p->addPests(3);
        CHECK(p->pests().size() == 3, "co 3 con sau");
        CHECK(p->health() > 84.9 && p->health() < 85.1, "health -5% moi con luc xuat hien (85)");
        p->advance(2);
        CHECK(p->health() > 78.9 && p->health() < 79.1, "2 phut x 3 con x 1%: con 79");
        CHECK(p->removePest(0) && p->pests().size() == 2, "bam gai 1 con");
        CHECK(!p->removePest(99), "chi so sai thi khong lam gi");
        p->advance(10);
        CHECK(p->pests().size() == 3, "bo mac 10 phut: moc them 1 con");
        auto q = PlantFactory::create("tomato");
        q->addPests(50);
        CHECK(q->pests().size() == 5, "toi da 5 con");
    }

    std::printf("== T5: offline ==\n");
    {
        auto p = PlantFactory::create("tomato");
        p->advance(480, cfg::kOfflineRate, true);
        CHECK(!p->isWithered(), "8 gio offline khong lam cay chet");
        CHECK(p->water() >= 9.9, "nuoc khong xuong duoi 10%");
        CHECK(p->isMature(), "cay van lon khi offline (240 phut tinh duoc)");
        auto o = PlantFactory::create("pumpkin");
        o->advance(60, cfg::kOfflineRate, true);
        CHECK(o->growthProgress() > 29.9 && o->growthProgress() < 30.1, "offline lon cham 50%: 60 phut = 30 phut lon");
    }

    std::printf("== T6: FruitTree hai nhieu lan ==\n");
    {
        auto p = PlantFactory::create("tomato");
        careAdvance(*p, 60);
        CHECK(p->isMature(), "ca chua chin sau 60 phut");
        auto* ft = dynamic_cast<FruitTree*>(p.get());
        CHECK(ft && ft->hasFruit(), "chin la co trai ngay");
        HarvestResult r = p->harvest();
        CHECK(r.success && r.coins == 40 && !r.slotFreed, "hai trai: 40 coins, cay o lai");
        CHECK(!p->harvest().success, "hai lien tiep lan 2: khong co trai");
        CHECK(p->frameIndex() == p->species().postHarvestFrame, "hinh hien thi sau khi hai");
        careAdvance(*p, 30);
        CHECK(ft->hasFruit(), "30 phut sau trai moc lai");
        CHECK(p->harvest().success, "hai duoc lan 2");
    }

    std::printf("== T7: gia ban theo health ==\n");
    {
        auto p = PlantFactory::create("cabbage");
        PlantState st = p->state();
        st.health = 50; st.stage = Stage::Mature; st.growthProgress = 45;
        p->setState(st);
        CHECK(p->harvest().coins == 45, "bap cai 90 x 50% health = 45");
    }

    std::printf("== T8: luu/doc trang thai ==\n");
    {
        auto p = PlantFactory::create("carrot");
        p->advance(10); p->waterPlant(); p->fertilize(); p->addPests(2);
        PlantState s = p->state();
        auto q = PlantFactory::fromState(s);
        CHECK(q && q->kind() == PlantKind::Crop, "tao lai dung lop");
        CHECK(q->water() == p->water() && q->nutrient() == p->nutrient() && q->health() == p->health(), "chi so giong het");
        CHECK(q->pests().size() == 2 && q->wouldDieIfFertilized() == p->wouldDieIfFertilized(), "sau va lich su bon giong het");
        CHECK(PlantFactory::create("khongco") == nullptr, "id sai tra ve nullptr");
    }

    std::printf("== T9: bo mac 12 gio game ==\n");
    {
        auto p = PlantFactory::create("pumpkin");
        p->advance(60 * 12);   // 12 gio game online, khong cham soc
        CHECK(p->isWithered(), "bo mac 12 gio game: heo");
    }

    std::printf("\n%s (%d that bai)\n", g_fail == 0 ? "TAT CA DAT" : "CO LOI", g_fail);
    return g_fail == 0 ? 0 : 1;
}
