#pragma once
// Toan bo tham so can bang game nam o day. Chinh so o day, khong chinh trong logic.
namespace pg::cfg {

// --- Nguoi choi ---
constexpr int    kStartCoins   = 100;
constexpr int    kStartSlots   = 1;
constexpr int    kMaxSlots     = 5;
constexpr int    kSlotPrices[4] = {200, 400, 800, 1600};  // gia mo slot 2..5
constexpr int    kMaxLevel     = 100;

// --- Nuoc ---
constexpr double kWaterDrainPerMin   = 1.0;   // -1% moi phut
constexpr double kWaterPerWatering   = 20.0;  // +20% moi lan tuoi
constexpr double kLowWater           = 15.0;  // duoi muc nay thi mat health
constexpr double kOkWater            = 40.0;  // tren muc nay thi hoi phuc health

// --- Dinh duong ---
constexpr double kNutrientPerFertilize  = 25.0;
constexpr double kFertilizeSkipMinutes  = 5.0;   // moi lan bon rut ngan 5 phut lon
constexpr int    kFertilizeLimit        = 3;     // bon qua 3 lan ...
constexpr double kFertilizeWindowMin    = 10.0;  // ... trong 10 phut thi cay chet
constexpr double kNutrientSlowHours     = 12.0;  // 12h dau sau khi bon: tut cham
constexpr double kNutrientSlowPerHour   = 1.0;   // 1%/gio
constexpr double kNutrientFastPerMin    = 0.1;   // sau 12h: 1% moi 10 phut
constexpr double kLowNutrient           = 20.0;  // duoi muc nay: health giam, lon cham 50%

// --- Health ---
constexpr double kHealthRegenPerMin = 0.2;
constexpr double kHealthLossPerMin  = 0.5;

// --- Offline ---
constexpr double kOfflineRate          = 0.5;    // cham 50%
constexpr double kOfflineMaxMinutes    = 480.0;  // toi da 8 gio
constexpr double kOfflineWaterFloor    = 10.0;   // offline khong lam nuoc xuong duoi 10%
constexpr double kOfflineNutrientFloor = 20.0;

// --- Sau ---
constexpr double kPestAwayThresholdMin = 15.0;   // vang >= 15 phut moi co su kien
constexpr double kPestChance           = 0.4;    // 40% moi cay
constexpr int    kPestMax              = 5;
constexpr double kPestInitialDamage    = 5.0;    // health -5% moi con luc xuat hien
constexpr double kPestDamagePerMin     = 1.0;    // -1%/phut moi con
constexpr double kPestRespawnMin       = 10.0;   // bo mac thi 10 phut them 1 con
constexpr int    kPestRemoveXp         = 2;

// --- Mini-game Bat sau (Bug Hunt) ---
constexpr double kHuntDurationSec   = 30.0;   // thoi luong mot van
constexpr double kHuntCooldownSec   = 120.0;  // phai cho 2 phut (gio that) moi choi lai
constexpr double kHuntFieldW        = 1.6;    // san ao 1.6 x 1.0 (ti le 16:10)
constexpr double kHuntFieldH        = 1.0;
constexpr double kHuntHitSlack      = 1.25;   // vung bam rong hon than sau 25%
constexpr int    kHuntMaxBugs       = 6;      // toi da so sau cung luc tren san
constexpr int    kHuntLadybugPenalty= -3;     // bam nham bo rua
constexpr int    kHuntComboPerLevel = 5;      // moi 5 con lien tiep tang 1 bac he so
constexpr int    kHuntMaxMultiplier = 3;
constexpr int    kHuntCoinsPerPoint = 1;
constexpr int    kHuntMaxCoins      = 150;    // tran thuong coins moi van
constexpr int    kHuntBugsPerXp     = 3;      // cu 3 con bat duoc = 1 XP (+1 XP moi sau vang)

} // namespace pg::cfg
