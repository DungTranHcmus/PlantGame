#include "BugHunt.h"
#include <algorithm>
#include <cmath>

namespace pg {
namespace {
constexpr double kPi = 3.14159265358979323846;
}

// ---------------- Bug ----------------

void Bug::headRandom(std::mt19937& rng) {
    std::uniform_real_distribution<double> ang(0.0, 2.0 * kPi);
    const double a = ang(rng);
    vx_ = std::cos(a) * speed();
    vy_ = std::sin(a) * speed();
}

void Bug::update(double dt, std::mt19937& rng) {
    age_ += dt;
    steerTimer_ -= dt;
    if (steerTimer_ <= 0) {
        steer(rng);
        steerTimer_ = steerInterval();
    }
    x_ += vx_ * dt;
    y_ += vy_ * dt;
    // cham mep san thi nay lai
    if (x_ < radius_)                       { x_ = radius_;                       vx_ =  std::abs(vx_); }
    if (x_ > cfg::kHuntFieldW - radius_)    { x_ = cfg::kHuntFieldW - radius_;    vx_ = -std::abs(vx_); }
    if (y_ < radius_)                       { y_ = radius_;                       vy_ =  std::abs(vy_); }
    if (y_ > cfg::kHuntFieldH - radius_)    { y_ = cfg::kHuntFieldH - radius_;    vy_ = -std::abs(vy_); }
}

bool Bug::contains(double px, double py) const {
    const double dx = px - x_, dy = py - y_;
    const double hit = radius_ * cfg::kHuntHitSlack;        // hoi rong tay de de bam tren man nho
    return dx * dx + dy * dy <= hit * hit;
}

void Caterpillar::steer(std::mt19937& rng) {
    std::uniform_int_distribution<int> coin(0, 1);
    std::uniform_real_distribution<double> wobble(-0.03, 0.03);
    vx_ = (coin(rng) ? 1.0 : -1.0) * speed();
    vy_ = wobble(rng);
}

// ---------------- BugHunt ----------------

void BugHunt::start() {
    bugs_.clear();
    state_ = State::Running;
    timeLeft_ = cfg::kHuntDurationSec;
    spawnTimer_ = 0.2;                                      // con dau tien xuat hien gan nhu ngay
    score_ = combo_ = 0;
    result_ = HuntResult{};
}

int BugHunt::multiplier() const {
    return std::min(cfg::kHuntMaxMultiplier, 1 + combo_ / cfg::kHuntComboPerLevel);
}

double BugHunt::nextSpawnDelay() {
    std::uniform_real_distribution<double> d(0.35, 0.8);
    const double progress = 1.0 - timeLeft_ / cfg::kHuntDurationSec;   // 0 -> 1: cang ve cuoi cang don dap
    return d(rng_) * (1.0 - 0.4 * progress);
}

void BugHunt::spawn() {
    std::uniform_real_distribution<double> ux(0.1, cfg::kHuntFieldW - 0.1);
    std::uniform_real_distribution<double> uy(0.1, cfg::kHuntFieldH - 0.1);
    std::uniform_int_distribution<int> roll(1, 100);
    const double x = ux(rng_), y = uy(rng_);
    const int r = roll(rng_);
    if (r <= 50)      bugs_.push_back(std::make_unique<Caterpillar>(x, y));   // 50%
    else if (r <= 80) bugs_.push_back(std::make_unique<Beetle>(x, y));        // 30%
    else if (r <= 95) bugs_.push_back(std::make_unique<Ladybug>(x, y));       // 15%
    else              bugs_.push_back(std::make_unique<GoldenBug>(x, y));     //  5%
}

void BugHunt::update(double dt) {
    if (!running()) return;
    dt = std::clamp(dt, 0.0, 0.25);                         // cua so bi treo thi khong "nhay" qua nhieu
    timeLeft_ -= dt;

    for (auto& b : bugs_) b->update(dt, rng_);
    bugs_.erase(std::remove_if(bugs_.begin(), bugs_.end(),
                               [](const std::unique_ptr<Bug>& b) { return b->expired(); }),
                bugs_.end());

    spawnTimer_ -= dt;
    if (spawnTimer_ <= 0 && static_cast<int>(bugs_.size()) < cfg::kHuntMaxBugs) {
        spawn();
        spawnTimer_ = nextSpawnDelay();
    }
    if (timeLeft_ <= 0) finish();
}

TapOutcome BugHunt::tap(double x, double y) {
    TapOutcome out;
    out.x = x; out.y = y;
    if (!running()) return out;

    for (int i = static_cast<int>(bugs_.size()) - 1; i >= 0; --i) {   // con xuat hien sau nam tren
        Bug& b = *bugs_[i];
        if (!b.contains(x, y)) continue;

        out.hit = true;
        out.kind = b.kind();
        out.x = b.x(); out.y = b.y();
        if (b.isFriend()) {
            out.points = b.basePoints();                    // am, khong nhan he so combo
            score_ = std::max(0, score_ + out.points);
            combo_ = 0;
            ++result_.friendsHit;
        } else {
            out.points = b.basePoints() * multiplier();
            score_ += out.points;
            ++combo_;
            result_.bestCombo = std::max(result_.bestCombo, combo_);
            ++result_.caught;
            if (b.kind() == BugKind::Golden) ++result_.golden;
        }
        bugs_.erase(bugs_.begin() + i);
        return out;
    }
    combo_ = 0;                                             // bam hut: mat combo
    ++result_.misses;
    return out;
}

void BugHunt::finishEarly() {
    if (running()) finish();
}

void BugHunt::finish() {
    state_ = State::Finished;
    timeLeft_ = std::max(0.0, timeLeft_);
    bugs_.clear();
    result_.score = score_;
    result_.coins = std::min(cfg::kHuntMaxCoins, score_ * cfg::kHuntCoinsPerPoint);
    result_.xp = result_.caught / cfg::kHuntBugsPerXp + result_.golden;
}

} // namespace pg
