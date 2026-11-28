#pragma once
#include <random>
#include "Common.h"
#include "Garden.h"

namespace pg {

// Su kien sau: goi khi nguoi choi vao lai game sau mot thoi gian.
class PestEvent {
public:
    // Tra ve tong so sau vua xuat hien tren ca khu vuon.
    // Vang < kPestAwayThresholdMin thi khong co gi xay ra.
    // So sau moi cay = 1 + (gio vang / 2), toi da kPestMax.
    static int onLogin(Garden& garden, Minutes awayMinutes, std::mt19937& rng);
};

} // namespace pg
