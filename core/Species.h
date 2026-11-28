#pragma once
#include <string>
#include <vector>
#include "Common.h"

namespace pg {

// Du lieu mo ta mot loai cay (data-driven): them loai moi = them 1 dong, khong can lop moi.
struct SpeciesInfo {
    std::string id;           // "rose", "orange"...
    std::string displayName;
    PlantKind   kind;
    int         seedPrice;    // gia hat o Shop
    int         basePrice;    // Flower: gia ban; FruitTree: gia moi lan hai trai; Ornamental: 0
    Minutes     growMinutes;  // thoi gian tu hat den ra hoa/trai
    Minutes     regrowMinutes = 0;  // chi cho FruitTree: trai moc lai
    double      xpPerHour = 0;      // chi cho Ornamental: XP bi dong moi gio
    int         harvestXp = 0;
};

inline const std::vector<SpeciesInfo>& speciesCatalog() {
    static const std::vector<SpeciesInfo> kCatalog = {
        {"sunflower", "Huong duong", PlantKind::Flower,     30,  70, 30, 0,  0, 10},
        {"rose",      "Hoa hong",    PlantKind::Flower,     50, 120, 40, 0,  0, 15},
        {"orange",    "Cay cam",     PlantKind::FruitTree,  80,  60, 60, 30, 0, 10},
        {"cactus",    "Xuong rong",  PlantKind::Ornamental, 60,   0, 90, 0,  5, 0},
    };
    return kCatalog;
}

// Hai lua chon luc dang ky: 1 = hoa, 2 = cay
inline const char* starterFlowerId() { return "rose"; }
inline const char* starterTreeId()   { return "orange"; }

} // namespace pg
