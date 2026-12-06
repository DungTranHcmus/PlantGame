#include "QuestCommon.h"
#include <QDate>
#include <QDateTime>
#include <QTime>
#include "PixelTheme.h"

namespace ui::quest {
namespace {

struct TypeInfo { const char* file; const char* fallback; };

TypeInfo infoFor(pg::QuestType t) {
    switch (t) {
        case pg::QuestType::Login:     return {"quest_login",     "sun"};
        case pg::QuestType::Water:     return {"quest_water",     "drop"};
        case pg::QuestType::Fertilize: return {"quest_fertilize", "sack"};
        case pg::QuestType::Plant:     return {"quest_plant",     "sprout"};
        case pg::QuestType::Harvest:   return {"quest_harvest",   "leaf"};
        case pg::QuestType::EarnCoins: return {"quest_coins",     "coin"};
    }
    return {"", "leaf"};
}

QPixmap load(const QString& file, const char* fallback, int size) {
    QPixmap pm(QStringLiteral(":/assets/ui/quest/%1.png").arg(file));
    if (pm.isNull()) pm = theme::icon(QString::fromLatin1(fallback), 3);
    return pm.scaled(size, size, Qt::KeepAspectRatio, Qt::FastTransformation);   // giu net pixel
}

} // namespace

QString title(const pg::Quest& q) {
    switch (q.type) {
        case pg::QuestType::Login:     return QStringLiteral("Daily login");
        case pg::QuestType::Water:     return QStringLiteral("Water x%1").arg(q.target);
        case pg::QuestType::Fertilize: return QStringLiteral("Fertilize x%1").arg(q.target);
        case pg::QuestType::Plant:     return QStringLiteral("Plant x%1").arg(q.target);
        case pg::QuestType::Harvest:   return QStringLiteral("Harvest x%1").arg(q.target);
        case pg::QuestType::EarnCoins: return QStringLiteral("Earn %1 coins").arg(q.target);
    }
    return {};
}

QString rewardText(const pg::Quest& q) {
    return QStringLiteral("+%1 coins, +%2 XP").arg(q.rewardCoins).arg(q.rewardXp);
}

QPixmap iconFor(pg::QuestType type, int size) {
    const TypeInfo info = infoFor(type);
    return load(QString::fromLatin1(info.file), info.fallback, size);
}

QPixmap headerIcon(int size) { return load(QStringLiteral("quest_header"), "leaf", size); }

QString resetText() {
    const QDateTime now = QDateTime::currentDateTime();
    const QDateTime midnight(now.date().addDays(1), QTime(0, 0));
    const qint64 secs = qMax<qint64>(0, now.secsTo(midnight));
    return QStringLiteral("%1h %2m").arg(secs / 3600).arg((secs % 3600) / 60, 2, 10, QLatin1Char('0'));
}

int claimableCount(const pg::DailyQuests& quests) {
    int n = 0;
    for (const pg::Quest& q : quests.all()) if (q.claimable()) ++n;
    return n;
}

} // namespace ui::quest
