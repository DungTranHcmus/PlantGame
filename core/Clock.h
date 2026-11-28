#pragma once
#include <chrono>
#include "Common.h"

namespace pg {

// Dong ho game. timeScale cho phep TUA NHANH de demo (x1, x10, x60).
class Clock {
public:
    void   setTimeScale(double s) { scale_ = s; }
    double timeScale() const { return scale_; }

    // Phut trong game troi qua ke tu lan tick truoc (da nhan timeScale)
    Minutes tick();

    static Timestamp nowSeconds();   // gio that, dung de luu moc thoat game

private:
    std::chrono::steady_clock::time_point last_ = std::chrono::steady_clock::now();
    double scale_ = 1.0;
};

} // namespace pg
