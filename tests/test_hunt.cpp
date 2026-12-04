// Kiem thu mini-game Bat sau (khong can Qt).
#include <cstdio>
#include <filesystem>
#include <fstream>
#include "../core/BugHunt.h"
#include "../core/Player.h"
#include "../core/SaveManager.h"

using namespace pg;
namespace fs = std::filesystem;

static int g_fail = 0;
#define CHECK(cond, msg) do { \
    if (cond) std::printf("  [OK]   %s\n", msg); \
    else { std::printf("  [FAIL] %s  (dong %d)\n", msg, __LINE__); ++g_fail; } } while (0)

// Choi "bot": cu moi khung hinh bam vao con sau dau tien thuoc loai co loi
static void playBot(BugHunt& g, bool tapFriends) {
    while (g.running()) {
        g.update(1.0 / 60.0);
        for (const auto& b : g.bugs()) {
            if (b->isFriend() && !tapFriends) continue;
            g.tap(b->x(), b->y());
            break;
        }
    }
}

int main() {
    std::printf("== T1: da hinh - moi loai sau tu khai bao diem ==\n");
    {
        Caterpillar c(0.5, 0.5); Beetle b(0.5, 0.5); Ladybug l(0.5, 0.5); GoldenBug g(0.5, 0.5);
        const Bug* all[] = {&c, &b, &l, &g};
        CHECK(all[0]->basePoints() == 1 && all[1]->basePoints() == 3 && all[3]->basePoints() == 10, "diem: sau 1, bo canh cung 3, sau vang 10");
        CHECK(all[2]->isFriend() && !all[0]->isFriend(), "bo rua la sau 'ban', cac loai kia thi khong");
        CHECK(all[3]->kind() == BugKind::Golden, "kind() tra dung loai qua con tro lop co so");
    }

    std::printf("== T2: chuyen dong nam trong san, het tuoi thi bien mat ==\n");
    {
        std::mt19937 rng(1);
        Beetle b(0.8, 0.5);
        bool inside = true;
        for (int i = 0; i < 600; ++i) {
            b.update(1.0 / 60.0, rng);
            if (b.x() < 0 || b.x() > cfg::kHuntFieldW || b.y() < 0 || b.y() > cfg::kHuntFieldH) inside = false;
        }
        CHECK(inside, "10 giay chay: bo canh cung khong bao gio ra khoi san");
        CHECK(b.expired(), "het tuoi tho thi expired()");
    }

    std::printf("== T3: bam trung / bam hut / combo ==\n");
    {
        BugHunt g(42);
        g.start();
        CHECK(g.running() && g.timeLeft() == cfg::kHuntDurationSec, "start(): dang chay, du 30 giay");
        for (int i = 0; i < 120 && g.bugs().empty(); ++i) g.update(1.0 / 60.0);
        CHECK(!g.bugs().empty(), "sau xuat hien khi choi");

        TapOutcome miss = g.tap(-5, -5);
        CHECK(!miss.hit && g.combo() == 0, "bam ra ngoai: hut, combo = 0");

        // ep 6 con sau thuong lien tiep de kiem tra he so combo
        BugHunt h(7);
        h.start();
        int caught = 0;
        while (caught < 6 && h.running()) {
            h.update(1.0 / 60.0);
            for (const auto& b : h.bugs())
                if (!b->isFriend()) { if (h.tap(b->x(), b->y()).hit) ++caught; break; }
        }
        CHECK(h.combo() == 6 && h.multiplier() == 2, "6 con lien tiep -> combo 6, he so x2");
        const int before = h.score();
        h.tap(-5, -5);
        CHECK(h.combo() == 0 && h.multiplier() == 1 && h.score() == before, "bam hut: mat combo, khong mat diem");
    }

    std::printf("== T4: bam nham bo rua bi tru diem (khong am, khong nhan combo) ==\n");
    {
        BugHunt g(3);
        g.start();
        bool done = false;
        for (int i = 0; i < 60 * 30 && !done; ++i) {
            g.update(1.0 / 60.0);
            for (const auto& b : g.bugs())
                if (b->isFriend()) {
                    TapOutcome o = g.tap(b->x(), b->y());
                    CHECK(o.hit && o.points == cfg::kHuntLadybugPenalty, "bam bo rua: points = -3");
                    CHECK(g.score() >= 0 && g.combo() == 0, "diem khong xuong duoi 0, combo ve 0");
                    done = true; break;
                }
        }
        CHECK(done, "trong 30 giay co xuat hien bo rua");
    }

    std::printf("== T5: het gio -> finished, thuong dung cong thuc, co tran ==\n");
    {
        BugHunt g(11);
        g.start();
        playBot(g, false);
        const HuntResult& r = g.result();
        CHECK(g.finished() && g.timeLeft() == 0, "het gio: finished");
        CHECK(r.caught > 5, "bot bat duoc kha nhieu sau");
        CHECK(r.score == g.score() && r.coins == std::min(cfg::kHuntMaxCoins, r.score), "coins = diem (co tran)");
        CHECK(r.xp == r.caught / cfg::kHuntBugsPerXp + r.golden, "xp theo so sau bat duoc");
        CHECK(r.friendsHit == 0, "bot khong bam bo rua");
        g.tap(0.5, 0.5);
        CHECK(g.score() == r.score, "het gio roi thi bam khong con tac dung");

        BugHunt e(5);
        e.start();
        for (int i = 0; i < 30; ++i) e.update(1.0 / 60.0);
        e.finishEarly();
        CHECK(e.finished() && e.result().coins >= 0, "finishEarly(): ket thuc ngay, van tinh thuong");
    }

    std::printf("== T6: Player - nhan thuong + cooldown ==\n");
    {
        Player p("anna");
        const Timestamp now = 1'000'000;
        CHECK(p.canHunt(now), "tai khoan moi choi duoc ngay");
        HuntResult r; r.caught = 9; r.coins = 40; r.xp = 3;
        const int coins0 = p.coins();
        p.claimHunt(r, now);
        CHECK(p.coins() == coins0 + 40 && p.bugsCaught() == 9, "cong coins va dem sau da bat");
        CHECK(!p.canHunt(now + 10), "sau khi choi: dang cho");
        CHECK(p.secondsUntilHunt(now + 100) == 20, "con 20 giay (120 - 100)");
        CHECK(p.canHunt(now + 120), "het 120 giay: choi lai duoc");
        CHECK(p.secondsUntilHunt(now - 9999) == static_cast<Timestamp>(cfg::kHuntCooldownSec),
              "dong ho bi chinh lui: cho toi da 1 chu ky");
    }

    std::printf("== T7: luu / nap, va doc duoc file cu (khong co dong hunt) ==\n");
    {
        const std::string path = (fs::temp_directory_path() / "pg_hunt_test.txt").string();
        Player a("bob");
        a.setHuntReadyAt(12345);
        a.setBugsCaught(77);
        CHECK(SaveManager::save(a, path), "luu file");
        Player b("x");
        CHECK(SaveManager::load(b, path), "nap file");
        CHECK(b.huntReadyAt() == 12345 && b.bugsCaught() == 77, "cooldown va so sau da bat duoc khoi phuc");

        // gia lap file cu: cat bo dong cuoi "hunt ..."
        std::ifstream in(path); std::string all((std::istreambuf_iterator<char>(in)), {}); in.close();
        const auto pos = all.rfind("hunt ");
        CHECK(pos != std::string::npos, "file moi co dong hunt");
        std::ofstream out(path, std::ios::trunc); out << all.substr(0, pos); out.close();
        Player c("y");
        c.setBugsCaught(5);
        CHECK(SaveManager::load(c, path), "file cu (khong co dong hunt) van nap duoc");
        CHECK(c.huntReadyAt() == 0 && c.bugsCaught() == 0, "truong moi ve mac dinh");
        fs::remove(path);
    }

    std::printf(g_fail ? "\n%d KIEM TRA THAT BAI\n" : "\nTAT CA DEU DAT\n", g_fail);
    return g_fail ? 1 : 0;
}
