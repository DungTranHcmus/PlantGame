#pragma once
// Phan dung chung cho thanh nhiem vu thu gon (QuestBar) va man nhiem vu day du (QuestOverlay).
#include <QPixmap>
#include <QString>
#include "core/DailyQuests.h"

namespace ui::quest {

QString title(const pg::Quest& q);            // "Water x5", "Earn 100 coins", "Daily login"
QString rewardText(const pg::Quest& q);       // "+25 coins, +5 XP"
// Icon nhiem vu: assets/ui/quest/<ten>.png (32x32) neu co, khong thi icon ve bang code (PixelIcons)
QPixmap iconFor(pg::QuestType type, int size);
QPixmap headerIcon(int size);                 // assets/ui/quest/quest_header.png
QString resetText();                          // thoi gian con lai toi 0h00, vd "5h 12m"
int     claimableCount(const pg::DailyQuests& quests);

} // namespace ui::quest
