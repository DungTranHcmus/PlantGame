#pragma once
#include <cstdint>

namespace pg {

using Minutes   = double;        // thoi gian TRONG GAME, don vi phut
using Timestamp = std::int64_t;  // giay (epoch), dung cho moc thoat game

enum class PlantKind { Flower, FruitTree, Ornamental };

// Hat -> Mam -> Lon -> Ra hoa/trai ; Withered = heo hoac chet
enum class Stage { Seed, Sprout, Grown, Mature, Withered };

struct HarvestResult {
    bool success   = false;  // false neu cay chua chin
    int  coins     = 0;
    int  xp        = 0;
    bool slotFreed = false;  // true: slot tro lai trong (hoa)
};

} // namespace pg
