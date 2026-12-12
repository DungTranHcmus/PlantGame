#include "Achievements.h"
#include "Config.h"
#include "Player.h"

namespace pg {

// Bang thanh tich + phan thuong. Muon can bang game: sua so o day.
//   id                 ten               mo ta                  target           coins xp  tien do
const std::vector<AchievementDef>& achievementDefs() {
    static const std::vector<AchievementDef> list = {
        {"green_thumb",     "Green Thumb",     "Reach level 5",      5,               50,  20,
            [](const Player& p) { return p.progress().level; }},
        {"master_gardener", "Master Gardener", "Reach level 10",     10,              150, 60,
            [](const Player& p) { return p.progress().level; }},
        {"bug_catcher",     "Bug Catcher",     "Catch 10 bugs",      10,              40,  15,
            [](const Player& p) { return p.bugsCaught(); }},
        {"bug_hunter",      "Bug Hunter",      "Catch 50 bugs",      50,              150, 50,
            [](const Player& p) { return p.bugsCaught(); }},
        {"landowner",       "Landowner",       "Unlock 3 pots",      3,               60,  20,
            [](const Player& p) { return p.garden().unlockedCount(); }},
        {"full_garden",     "Full Garden",     "Unlock all 5 pots",  cfg::kMaxSlots,  200, 80,
            [](const Player& p) { return p.garden().unlockedCount(); }},
    };
    return list;
}

} // namespace pg
