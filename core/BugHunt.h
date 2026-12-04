#pragma once
// Mini-game "Bat sau" (Bug Hunt): 30 giay, sau bo tren khu vuon, nguoi choi bam de bat.
//   - Bug la lop co so truu tuong; Caterpillar / Beetle / Ladybug / GoldenBug ke thua va
//     tu quyet dinh cach di chuyen, diem so (da hinh).
//   - BugHunt la luat choi: sinh sau, xu ly cu bam, tinh diem + combo, tinh thuong.
//   - Khong phu thuoc Qt (kiem thu bang console). Toa do nam trong san ao kHuntFieldW x kHuntFieldH;
//     lop ui/ chi viec ve va doi toa do chuot.
#include <memory>
#include <random>
#include <vector>
#include "Config.h"

namespace pg {

enum class BugKind { Caterpillar, Beetle, Ladybug, Golden };

class Bug {
public:
    Bug(double x, double y, double radius, double lifetime)
        : x_(x), y_(y), radius_(radius), lifetime_(lifetime) {}
    virtual ~Bug() = default;

    virtual BugKind kind() const = 0;
    virtual int     basePoints() const = 0;           // > 0: sau that; < 0: bo ich (bam vao bi tru diem)
    bool            isFriend() const { return basePoints() < 0; }

    void update(double dt, std::mt19937& rng);        // gia di + di chuyen + doi huong dinh ky
    bool expired() const { return age_ >= lifetime_; }
    bool contains(double px, double py) const;        // diem bam co nam trong than sau khong

    double x() const { return x_; }
    double y() const { return y_; }
    double vx() const { return vx_; }
    double vy() const { return vy_; }
    double radius() const { return radius_; }
    double lifeLeft() const { return lifetime_ - age_; }

protected:
    virtual double speed() const = 0;                 // toc do (don vi san / giay)
    virtual double steerInterval() const = 0;         // bao lau doi huong 1 lan (giay)
    virtual void   steer(std::mt19937& rng) = 0;      // chon huong moi
    void headRandom(std::mt19937& rng);               // di theo goc ngau nhien voi toc do speed()

    double x_, y_, radius_;
    double vx_ = 0, vy_ = 0;

private:
    double lifetime_;
    double age_ = 0;
    double steerTimer_ = 0;                           // = 0: lan update dau tien se chon huong ngay
};

class Caterpillar : public Bug {          // sau: cham, bo ngang, de bat
public:
    Caterpillar(double x, double y) : Bug(x, y, 0.075, 4.5) {}
    BugKind kind() const override { return BugKind::Caterpillar; }
    int basePoints() const override { return 1; }
protected:
    double speed() const override { return 0.14; }
    double steerInterval() const override { return 1.2; }
    void steer(std::mt19937& rng) override;
};

class Beetle : public Bug {               // bo canh cung: nhanh, doi huong lien tuc
public:
    Beetle(double x, double y) : Bug(x, y, 0.065, 2.6) {}
    BugKind kind() const override { return BugKind::Beetle; }
    int basePoints() const override { return 3; }
protected:
    double speed() const override { return 0.45; }
    double steerInterval() const override { return 0.4; }
    void steer(std::mt19937& rng) override { headRandom(rng); }
};

class Ladybug : public Bug {              // bo rua: ban cua cay, bam vao bi tru diem
public:
    Ladybug(double x, double y) : Bug(x, y, 0.06, 3.5) {}
    BugKind kind() const override { return BugKind::Ladybug; }
    int basePoints() const override { return cfg::kHuntLadybugPenalty; }
protected:
    double speed() const override { return 0.2; }
    double steerInterval() const override { return 0.8; }
    void steer(std::mt19937& rng) override { headRandom(rng); }
};

class GoldenBug : public Bug {            // sau vang: hiem, rat nhanh, bien mat som, nhieu diem
public:
    GoldenBug(double x, double y) : Bug(x, y, 0.06, 1.8) {}
    BugKind kind() const override { return BugKind::Golden; }
    int basePoints() const override { return 10; }
protected:
    double speed() const override { return 0.7; }
    double steerInterval() const override { return 0.25; }
    void steer(std::mt19937& rng) override { headRandom(rng); }
};

struct HuntResult {
    int caught = 0;        // so sau da bat (gom ca sau vang)
    int golden = 0;
    int friendsHit = 0;    // so lan bam nham bo rua
    int misses = 0;        // so lan bam hut
    int bestCombo = 0;
    int score = 0;
    int coins = 0;         // thuong quy doi tu diem
    int xp = 0;
};

// Ket qua cua mot cu bam, de UI hien chu bay (+3, -3, miss ...)
struct TapOutcome {
    bool     hit = false;
    BugKind  kind = BugKind::Caterpillar;
    int      points = 0;
    double   x = 0, y = 0;
};

class BugHunt {
public:
    explicit BugHunt(unsigned seed = std::random_device{}()) : rng_(seed) {}

    void start();                        // bat dau van moi (xoa het van truoc)
    void update(double dt);              // dt: giay that; het gio thi tu ket thuc
    TapOutcome tap(double x, double y);  // bam vao toa do san
    void finishEarly();                  // bo cuoc giua chung: van tinh thuong phan da bat

    bool   running()  const { return state_ == State::Running; }
    bool   finished() const { return state_ == State::Finished; }
    double timeLeft() const { return timeLeft_; }
    int    score() const { return score_; }
    int    combo() const { return combo_; }
    int    multiplier() const;           // 1 + combo/5, toi da kHuntMaxMultiplier
    const std::vector<std::unique_ptr<Bug>>& bugs() const { return bugs_; }
    const HuntResult& result() const { return result_; }   // chi co nghia khi finished()

private:
    enum class State { Idle, Running, Finished };

    void spawn();
    double nextSpawnDelay();
    void finish();

    std::mt19937 rng_;
    State  state_ = State::Idle;
    double timeLeft_ = 0;
    double spawnTimer_ = 0;
    int    score_ = 0, combo_ = 0;
    HuntResult result_;
    std::vector<std::unique_ptr<Bug>> bugs_;
};

} // namespace pg
