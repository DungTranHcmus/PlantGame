#pragma once
#include <memory>
#include <string>
#include "Plant.h"

namespace pg {

class GardenSlot {
public:
    bool   empty() const { return !plant_; }
    Plant* plant() const { return plant_.get(); }
    void   plantSeed(std::unique_ptr<Plant> p) { plant_ = std::move(p); }
    void   clear() { plant_.reset(); }               // xuc cay

    const std::string& potSkinId() const { return potSkinId_; }
    const std::string& decorId()   const { return decorId_; }
    void setPotSkin(std::string id) { potSkinId_ = std::move(id); }
    void setDecor(std::string id)   { decorId_ = std::move(id); }

private:
    std::unique_ptr<Plant> plant_;
    std::string potSkinId_ = "pot_default";
    std::string decorId_;
};

} // namespace pg
