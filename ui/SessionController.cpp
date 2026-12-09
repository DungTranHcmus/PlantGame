#include "SessionController.h"
#include <QDate>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <memory>
#include "core/Clock.h"
#include "core/GameManager.h"
#include "core/PlantFactory.h"
#include "core/Player.h"
#include "core/SaveManager.h"
#include "ui/GameActions.h"        // ui::kFertilizerId

namespace ui {

namespace {

constexpr int kStartFertilizer = 3;       // tạm: khi chưa có Shop thì tặng sẵn vài bao phân
constexpr int kAutosaveTicks   = 30;      // tự lưu mỗi 30 giây

// Khoá ngày theo GIỜ MÁY (đổi lúc 0h00): core/ không biết giờ nên phía UI tính rồi đưa vào
int todayKey() { return static_cast<int>(QDate::currentDate().toJulianDay()); }

// Thư mục dữ liệu người dùng: <AppData>/PlantGame/accounts và /saves
QString dataDir(const char* sub) {
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/" + sub;
    QDir().mkpath(dir);
    return dir;
}

} // namespace

SessionController::SessionController(pg::Player& player, QObject* parent)
    : QObject(parent), m_player(player),
      m_authManager(m_hasher, dataDir("accounts").toStdString()) {}

QString SessionController::savePath(const QString& userKey) const {
    return dataDir("saves") + "/" + userKey + ".txt";
}

SessionResult SessionController::signUp(const QString& user, const QString& pass, const QString& starterId) {
    const QString key = user.trimmed().toLower();   // không phân biệt hoa thường (Windows cũng vậy)
    switch (m_authManager.registerUser(key.toStdString(), pass.toStdString())) {
        case pg::AuthResult::Ok: break;
        case pg::AuthResult::UsernameTaken:
            return {false, "Username already taken."};
        default:
            return {false, "Username: 3-20 letters, digits or _.\nPassword: at least 6 characters."};
    }

    // Ván mới: 1 slot, cây khởi đầu người chơi đã chọn, vài bao phân (tạm, đến khi có Shop)
    m_player = pg::Player(user.trimmed().toStdString());
    std::unique_ptr<pg::Plant> starter = pg::PlantFactory::create(starterId.toStdString());
    if (!starter) starter = pg::PlantFactory::create(pg::starterCropId());
    m_player.garden().slot(0).plantSeed(std::move(starter));
    m_player.inventory().add(kFertilizerId, kStartFertilizer);

    m_userKey = key;
    m_inGame = true;                                // để save() chịu ghi file
    if (!save()) {
        m_inGame = false;
        m_userKey.clear();
        return {false, "Could not create the save file."};
    }
    return {true, {}};
}

SessionResult SessionController::logIn(const QString& user, const QString& pass) {
    const QString key = user.trimmed().toLower();
    switch (m_authManager.login(key.toStdString(), pass.toStdString())) {
        case pg::AuthResult::Ok: break;
        case pg::AuthResult::UserNotFound:
            return {false, "Account not found."};
        case pg::AuthResult::WrongPassword:
            return {false, "Wrong password."};
        default:
            return {false, "Invalid username or password."};
    }

    // Đọc vào đối tượng tạm: nếu file hỏng thì không làm hỏng trạng thái hiện tại
    pg::Player loaded(user.trimmed().toStdString());
    const QString path = savePath(key);
    if (QFile::exists(path)) {
        if (!pg::SaveManager::load(loaded, path.toStdString()))
            return {false, "Could not read the save file."};
    } else {
        // Có tài khoản nhưng chưa có file lưu: bắt đầu ván mới
        loaded.garden().slot(0).plantSeed(pg::PlantFactory::create(pg::starterCropId()));
        loaded.inventory().add(kFertilizerId, kStartFertilizer);
    }
    m_player = std::move(loaded);
    m_userKey = key;
    return {true, {}};
}

void SessionController::beginPlaying() {
    m_inGame = true;
    m_autosaveTicks = 0;
    // Offline (chậm 50%, tối đa 8 giờ) rồi sự kiện sâu: do GameManager (core) tính
    pg::GameManager::instance().startSession(m_player, pg::Clock::nowSeconds());
    refreshDailyQuests();                           // ngày mới: 3 nhiệm vụ mới (nhiệm vụ đăng nhập xong sẵn)
}

bool SessionController::endSession() {
    pg::GameManager::instance().endSession(pg::Clock::nowSeconds());
    const bool ok = save();
    m_inGame = false;                               // dừng tick + tự lưu ngay
    m_userKey.clear();
    return ok;
}

bool SessionController::save() {
    if (!m_inGame) return false;
    m_player.setLastLogout(pg::Clock::nowSeconds());   // mốc để tính offline lần sau (kể cả khi bị tắt đột ngột)
    return pg::SaveManager::save(m_player, savePath(m_userKey).toStdString());
}

bool SessionController::autosaveDue() {
    if (++m_autosaveTicks < kAutosaveTicks) return false;
    m_autosaveTicks = 0;
    return true;
}

bool SessionController::refreshDailyQuests() {
    return m_player.refreshQuests(todayKey(), pg::GameManager::instance().rng());
}

bool SessionController::renameUser(const QString& oldKey, const QString& newKey) {
    m_userKey = newKey;
    if (!save()) return false;                      // save mới ghi được thì mới xoá save cũ
    if (oldKey != newKey) QFile::remove(savePath(oldKey));
    return true;
}

} // namespace ui
