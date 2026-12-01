#include "Clock.h"

namespace pg {

Minutes Clock::tick() {
    const auto now = std::chrono::steady_clock::now();
    const std::chrono::duration<double> elapsed = now - last_;
    last_ = now;
    return elapsed.count() / 60.0 * scale_;   // giay that -> phut game
}

Timestamp Clock::nowSeconds() {
    using namespace std::chrono;
    return duration_cast<seconds>(system_clock::now().time_since_epoch()).count();
}

} // namespace pg
