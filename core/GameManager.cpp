#include "GameManager.h"
#include <algorithm>
#include "PestEvent.h"

namespace pg {

GameManager& GameManager::instance() {
    static GameManager gm;
    return gm;
}

void GameManager::startSession(Player& player, Timestamp nowSeconds) {
    player_ = &player;
    clock_ = Clock();                         // dat lai moc tick
    if (player.lastLogout() > 0 && nowSeconds > player.lastLogout()) {
        const Minutes away = static_cast<double>(nowSeconds - player.lastLogout()) / 60.0;
        const Minutes counted = std::min(away, cfg::kOfflineMaxMinutes);
        player.garden().advanceAll(counted, cfg::kOfflineRate, true);   // offline cham 50%, toi da 8h
        PestEvent::onLogin(player.garden(), away, rng_);                // sau tan cong
    }
}

void GameManager::tick() {
    if (!player_) return;
    const Minutes m = clock_.tick();          // da nhan timeScale (tua nhanh de demo)
    player_->garden().advanceAll(m);
}

void GameManager::endSession(Timestamp nowSeconds) {
    if (player_) player_->setLastLogout(nowSeconds);
}

} // namespace pg
