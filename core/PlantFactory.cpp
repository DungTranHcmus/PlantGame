#include "PlantFactory.h"

namespace pg {

const SpeciesInfo* PlantFactory::find(const std::string& speciesId) {
    for (const SpeciesInfo& s : speciesCatalog())
        if (s.id == speciesId) return &s;
    return nullptr;
}

std::unique_ptr<Plant> PlantFactory::create(const std::string& speciesId) {
    const SpeciesInfo* s = find(speciesId);
    if (!s) return nullptr;
    switch (s->kind) {
        case PlantKind::Crop:       return std::make_unique<Crop>(*s);
        case PlantKind::FruitTree:  return std::make_unique<FruitTree>(*s);
        case PlantKind::Ornamental: return std::make_unique<OrnamentalPlant>(*s);
    }
    return nullptr;
}

std::unique_ptr<Plant> PlantFactory::fromState(const PlantState& state) {
    std::unique_ptr<Plant> p = create(state.speciesId);
    if (p) p->setState(state);
    return p;
}

} // namespace pg
