#pragma once
// Album suu tam (Index): ghi nho moi loai cay nguoi choi da TRONG / da THU HOACH bao nhieu lan.
// Thuan logic, khong phu thuoc Qt: giao dien Index (ui/IndexOverlay) chi doc du lieu o day.
#include <map>
#include <string>
#include "Species.h"

namespace pg {

enum class DiscoverState {
    Unknown,     // chua tung trong
    Planted,     // da trong nhung chua thu hoach lan nao
    Harvested    // da thu hoach it nhat 1 lan (tinh la "da suu tam")
};

struct CollectionEntry {
    int planted   = 0;   // so lan gieo hat thanh cong
    int harvested = 0;   // so lan thu hoach thanh cong
};

class Collection {
public:
    void recordPlanted(const std::string& speciesId);     // Player::plantSeed goi
    void recordHarvested(const std::string& speciesId);   // Player::harvest goi (khi thanh cong)
    void markSeen(const std::string& speciesId);          // cay dang o trong vuon khi nap save cu: it nhat la "da trong"

    DiscoverState stateOf(const std::string& speciesId) const;
    int planted(const std::string& speciesId) const;
    int harvested(const std::string& speciesId) const;

    // Chi dem cac loai CO TRONG catalog hien tai (bo loai da bi go khoi game, khong lam sai ti le)
    int discoveredCount() const;                           // so loai da trong it nhat 1 lan
    int completedCount() const;                            // so loai da thu hoach it nhat 1 lan
    static int totalSpecies() { return static_cast<int>(speciesCatalog().size()); }

    const std::map<std::string, CollectionEntry>& all() const { return entries_; }
    void restore(std::map<std::string, CollectionEntry> entries) { entries_ = std::move(entries); }   // SaveManager dung khi nap file

private:
    static constexpr int kMaxCount = 999999;               // chan tran so
    std::map<std::string, CollectionEntry> entries_;
};

} // namespace pg
