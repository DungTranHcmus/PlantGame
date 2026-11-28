#pragma once
#include <random>
#include "Clock.h"
#include "Player.h"
#include "Shop.h"

namespace pg {

// Singleton: diem dieu phoi duy nhat giua UI va logic.
class GameManager {
public:
    static GameManager& instance();
    GameManager(const GameManager&) = delete;
    GameManager& operator=(const GameManager&) = delete;

    // Vao game: tinh offline (cham 50%, toi da 8h) roi chay PestEvent
    void startSession(Player& player, Timestamp nowSeconds);
    // Goi moi giay boi QTimer: tinh phut troi qua roi advance ca khu vuon
    void tick();
    // Thoat game: ghi lai moc lastLogout
    void endSession(Timestamp nowSeconds);

    Player*        player() const { return player_; }
    Clock&         clock()  { return clock_; }
    const Shop&    shop() const { return shop_; }
    std::mt19937&  rng()    { return rng_; }

private:
    GameManager() : rng_(std::random_device{}()) {}

    Player*      player_ = nullptr;
    Clock        clock_;
    Shop         shop_;
    std::mt19937 rng_;
};

} // namespace pg
