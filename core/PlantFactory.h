#pragma once
#include <memory>
#include <string>
#include "Plant.h"

namespace pg {

// Factory: tao dung lop con theo kind cua loai cay. Tra ve nullptr neu id sai.
class PlantFactory {
public:
    static std::unique_ptr<Plant> create(const std::string& speciesId);
    static std::unique_ptr<Plant> fromState(const PlantState& state);
    static const SpeciesInfo*     find(const std::string& speciesId);
};

} // namespace pg
