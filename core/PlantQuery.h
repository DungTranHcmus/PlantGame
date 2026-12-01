#pragma once
#include "Plant.h"

namespace pg {

// Cay co the thu hoach ngay luc nay khong? (UI dung de hien nut/huy hieu "Ready")
// Khong thay doi trang thai cay, khac voi harvest().
inline bool readyToHarvest(const Plant& p) {
    if (!p.isMature()) return false;
    if (p.kind() == PlantKind::FruitTree)
        return static_cast<const FruitTree&>(p).hasFruit();
    return true;
}

} // namespace pg
