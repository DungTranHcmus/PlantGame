#include "ui/GameActions.h"
#include <QInputDialog>
#include <QMessageBox>
#include <QStringList>
#include <string>
#include "core/Config.h"        // pg::cfg::kPestRemoveXp
#include "core/PlantFactory.h"  // pg::PlantFactory, pg::speciesCatalog
#include "core/Player.h"
#include "ui/GameView.h"
#include "ui/HudCards.h"
#include "core/Clock.h"         // pg::Clock::nowSeconds
#include "ui/SoundManager.h"

namespace ui {

GameActions::GameActions(pg::Player& player, GameView* view, HudCards* hud,
                         QWidget* dialogParent, QObject* parent)
    : QObject(parent), m_player(player), m_view(view), m_hud(hud), m_dialogParent(dialogParent) {}

// --- chép từ MainWindow::selectedPlant ---
pg::Plant* GameActions::selectedPlant() const {
    if (m_selected >= m_player.garden().unlockedCount()) return nullptr;
    return m_player.garden().slot(m_selected).plant();
}

// --- doWater ---
void GameActions::water() {
    if (!m_view || m_view->isWatering() || m_view->isFertilizing() || m_view->isShoveling() || !selectedPlant()) return;
    m_waterSlot = m_selected;
    m_hud->lockWater();
    m_view->playWater();                            // nước thật được cộng khi onWaterPoured()
}

// --- lambda của GameView::waterPoured trong constructor MainWindow ---
void GameActions::onWaterPoured() {
    m_player.waterSlot(m_waterSlot);
    const auto rewards = m_player.takeRewards();
    if (!rewards.empty()) emit message("Watered!", rewards);   // <- announce -> emit message
    emit changed();                                            // <- refresh -> emit changed
}

// --- doFertilize ---
void GameActions::fertilize() {
    pg::Plant* p = selectedPlant();
    if (!m_view || m_view->isWatering() || m_view->isFertilizing() || m_view->isShoveling()) return;
    if (!p || p->isWithered() || m_player.inventory().count(kFertilizerId) <= 0) return;

    if (p->wouldDieIfFertilized()) {   // lần thứ 4 trong 10 phút => cảnh báo trước khi chết
        const auto answer = QMessageBox::warning(
            m_dialogParent, "Careful!",                        // <- this -> m_dialogParent
            "You fertilized this plant too many times in a short time.\n"
            "Fertilizing again will KILL it. Continue?",
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes) return;
    }
    m_fertSlot = m_selected;
    m_hud->lockFertilize();
    m_view->playFertilize();                        // phân thật được trừ khi onFertilizerLanded()
}

// --- lambda của GameView::fertilizerLanded ---
void GameActions::onFertilizerLanded() {
    if (m_player.useFertilizer(m_fertSlot)) {
        const pg::Plant* p = m_player.garden().slot(m_fertSlot).plant();
        if (p && p->isWithered()) emit error("The plant died from over-fertilizing...");
        else emit message("Fertilized: +25% nutrient, growth sped up.");
    }
    emit changed();
}

// --- doHarvest ---
void GameActions::harvest() {
    if (!selectedPlant()) return;
    const pg::HarvestResult r = m_player.harvest(m_selected);
    if (!r.success) {
        emit error("Not ready to harvest yet.");
        return;
    }
    SoundManager::instance().play(Sfx::Harvest);
    emit message(QString("Harvested! +%1 coins, +%2 XP").arg(r.coins).arg(r.xp),
                 m_player.takeRewards());
    emit changed();
}

// --- doShovel ---
void GameActions::shovel() {
    if (!m_view || m_view->isWatering() || m_view->isFertilizing() || m_view->isShoveling()) return;
    const pg::Plant* p = selectedPlant();
    if (!p) return;
    if (!p->isWithered()
        && QMessageBox::question(m_dialogParent, "Remove plant",
                                 "Remove this plant? You will not get anything back.")
               != QMessageBox::Yes)
        return;
    m_shovelSlot = m_selected;
    m_hud->lockShovel();
    m_view->playShovel();                           // cây thật được dọn khi onShovelHit()
}

// --- lưỡi xẻng cắm xuống (GameView::shovelHit) ---
void GameActions::onShovelHit() {
    m_player.shovel(m_shovelSlot);
    emit message("Plant removed.");
    emit changed();
}

// --- plantSeedInto ---
void GameActions::plantSeed(int slotIndex) {
    QStringList items;
    std::vector<std::string> ids;
    for (const pg::SpeciesInfo& s : pg::speciesCatalog()) {
        const int n = m_player.inventory().count("seed_" + s.id);
        if (n <= 0) continue;
        items << QString("%1 x%2 (grows in %3 min)")
                     .arg(QString::fromStdString(s.displayName)).arg(n).arg(static_cast<int>(s.growMinutes));
        ids.push_back(s.id);
    }
    if (items.isEmpty()) {
        emit error("You have no seeds. Buy some in the Shop!");
        return;
    }

    bool ok = false;
    const QString choice = QInputDialog::getItem(
        m_dialogParent, "Plant a seed", "Choose a seed from your bag:", items, 0, false, &ok);
    if (!ok) return;

    const std::string& speciesId = ids[static_cast<std::size_t>(items.indexOf(choice))];
    if (!m_player.plantSeed(slotIndex, speciesId)) {
        emit error("Could not plant that seed.");
        return;
    }
    const pg::SpeciesInfo* sp = pg::PlantFactory::find(speciesId);
    SoundManager::instance().play(Sfx::Plant);
    emit message(QString("Planted %1.").arg(sp ? QString::fromStdString(sp->displayName) : QString()));
    emit changed();
}

// --- unlockNextSlot ---
void GameActions::unlockNextSlot() {
    const int price = m_player.garden().nextSlotPrice();
    if (QMessageBox::question(m_dialogParent, "Unlock slot",
                              QString("Unlock a new slot for %1 coins?").arg(price))
        != QMessageBox::Yes)
        return;
    if (!m_player.buyNextSlot()) {
        QMessageBox::information(m_dialogParent, "Unlock slot", "Not enough coins to unlock a slot.");
        return;
    }
    emit message("New slot unlocked!");
    emit slotUnlocked(m_player.garden().unlockedCount() - 1);   // <- selectSlot(...) -> signal
}

// --- onPestClicked ---
void GameActions::onPestClicked(int slotIndex, int pestIndex) {
    if (!m_player.removePest(slotIndex, static_cast<std::size_t>(pestIndex))) return;
    emit message(QString("Pest removed! +%1 XP").arg(pg::cfg::kPestRemoveXp), m_player.takeRewards());
    emit changed();
}

// --- claimQuest ---
void GameActions::claimQuest(int index) {
    pg::QuestReward r;
    if (!m_player.claimQuest(index, r)) return;
    emit message(QString("Quest reward: +%1 coins, +%2 XP").arg(r.coins).arg(r.xp), m_player.takeRewards());
    emit saveRequested();                           // chốt "đã nhận" ngay, tránh nhận lại khi tắt đột ngột
    emit changed();
}

// --- claimAchievement ---
void GameActions::claimAchievement(int index) {
    pg::QuestReward r;
    if (!m_player.claimAchievement(index, r)) return;
    SoundManager::instance().play(Sfx::Achievement);   // tiếng nhận thưởng thành tích (chỉ khi claim thành công)
    emit message(QString("Achievement reward: +%1 coins, +%2 XP").arg(r.coins).arg(r.xp), m_player.takeRewards());
    emit saveRequested();                           // chốt "đã nhận" ngay, tránh nhận lại khi tắt đột ngột
    emit changed();
}

// --- onHuntReward ---
void GameActions::onHuntReward(const pg::HuntResult& r) {
    m_player.claimHunt(r, pg::Clock::nowSeconds());
    emit message(QString("Bug Hunt: %1 bugs caught! +%2 coins, +%3 XP").arg(r.caught).arg(r.coins).arg(r.xp),
                 m_player.takeRewards());
    emit saveRequested();                           // lưu ngay để cooldown không mất nếu tắt đột ngột
    emit changed();
}

} // namespace ui