#pragma once
#include <string>
#include <vector>
#include "Common.h"

namespace pg {

// Du lieu mo ta mot loai cay (data-driven): them loai moi = them 1 dong, khong can lop moi.
struct SpeciesInfo {
    std::string id;           // "radish", "tomato"...
    std::string displayName;
    PlantKind   kind;
    int         seedPrice;    // gia hat o Shop
    int         basePrice;    // Crop: gia ban; FruitTree: gia moi lan hai trai; Ornamental: 0
    Minutes     growMinutes;  // thoi gian tu hat den luc chin
    Minutes     regrowMinutes;// chi FruitTree: trai moc lai sau bao lau
    double      xpPerHour;    // chi Ornamental: XP dong moi gio
    int         harvestXp;
    int         frameCount;   // so anh trong thu muc assets
    std::string assetDir;     // ten thu muc trong assets/growing_plants/
    int         postHarvestFrame; // chi FruitTree: khung hien thi sau khi hai trai (0-based)
};

// Duong dan anh trong Qt resource, frame 0-based. Vi du ":/assets/growing_plants/tomat/tomat_1.png"
inline std::string framePath(const SpeciesInfo& s, int frame0) {
    return ":/assets/growing_plants/" + s.assetDir + "/" + s.assetDir + "_" +
           std::to_string(frame0 + 1) + ".png";
}

inline const std::vector<SpeciesInfo>& speciesCatalog() {
    static const std::vector<SpeciesInfo> kCatalog = {
        // id        name         kind                  seed base  grow regrow xp  hXp frames dir          postHarvest
        {"radish",   "Radish",    PlantKind::Crop,       10,  25,  15,  0,    0,  5,  8,  "radish",     0},
        {"carrot",   "Carrot",    PlantKind::Crop,       20,  50,  30,  0,    0,  8,  16, "carrot",     0},
        {"cabbage",  "Cabbage",   PlantKind::Crop,       35,  90,  45,  0,    0,  12, 20, "cabbage",    0},
        {"pumpkin",  "Pumpkin",    PlantKind::Crop,      100, 260,  90,  0,    0,  25, 20, "pumpkin",    0},
        {"tomato",   "Tomato",   PlantKind::FruitTree,  60,  40,  60,  30,   0,  10, 20, "tomat",      14},
        {"pepper",   "Pepper",        PlantKind::FruitTree,  50,  35,  50,  25,   0,  8,  12, "pepper",     6},
        {"eggplant", "Eggplant",    PlantKind::FruitTree,  55,  38,  50,  25,   0,  9,  9,  "eggplant",   5},
        {"cucumber", "Cucumber",   PlantKind::FruitTree,  60,  40,  60,  30,   0,  10, 20, "cucumber",   13},
        {"cosmo",     "Cosmo Flower",  PlantKind::Crop, 130,  380, 120, 0, 0, 35,  9, "cosmo",     0},
        {"daisy",     "Daisy Flower",  PlantKind::Crop, 160,  470, 150, 0, 0, 45, 10, "daisy",     0},
        {"sunflower", "Sunflower", PlantKind::Crop, 200,  620, 180, 0, 0, 55, 12, "sunflower", 0},
        {"lily",      "Lily Flower", PlantKind::Crop, 250,  800, 210, 0, 0, 65, 11, "lily",      0},
        {"lavender",  "Lavender Flower",   PlantKind::Crop, 300,  960, 240, 0, 0, 75, 13, "lavender",  0},
        {"daffodil",  "Daffodil Flower",   PlantKind::Crop, 350, 1150, 270, 0, 0, 85, 14, "daffodil",  0},
    };
    return kCatalog;
}

// Hai lua chon luc dang ky: cay thu 1 lan hoac cay hai trai
inline const char* starterCropId()  { return "radish"; }
inline const char* starterFruitId() { return "tomato"; }

} // namespace pg
