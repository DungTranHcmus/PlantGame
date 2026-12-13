#pragma once
// Thong so ve cua tung skin chau (chi la du lieu hien thi, khong thuoc core/).
// rimRow = hang pixel TRONG sprite chau, noi goc cay dung (tam mieng chau).
// Them skin moi: ve PNG nen trong suot, them 1 dong vao bang duoi day.
#include <string>

namespace ui {

inline double potRimRow(const std::string& assetPath) {
    struct Row { const char* key; double row; };
    static const Row table[] = {
        {"chau1",          7},    // Basic pot (chau mac dinh)
        {"chau_bunny",    31},
        {"chau_cappy",     8},    // Capybara
        {"chau_hollow",   21},    // Hollow Knight
        {"chau_murshroom", 7},
        {"chau_octopus",   7},
    };
    for (const Row& r : table)
        if (assetPath.find(r.key) != std::string::npos) return r.row;
    return 4;
}

// So hang pixel (trong sprite chau) ma chau treo duoc nang LEN so voi diem treo cua day.
// Day van ket thuc o diem treo cu, nen 2 moc tron cua day nam khuat sau than chau (rong hon mieng chau)
// thay vi lo ra ben canh. Chi ap dung khi chau dang treo; chau dung tren san bo qua. Skin moi khong co trong bang = 0.
inline double potHangLift(const std::string& assetPath) {
    struct Row { const char* key; double rows; };
    static const Row table[] = {
        {"chau_bunny",     11},
        {"chau_murshroom",  9},
        {"chau_octopus",    7},
    };
    for (const Row& r : table)
        if (assetPath.find(r.key) != std::string::npos) return r.rows;
    return 0;
}

constexpr const char* kDefaultPotAsset = "assets/pots/chau1.png";

} // namespace ui
