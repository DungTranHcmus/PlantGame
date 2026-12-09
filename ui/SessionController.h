#pragma once
// Phiên đăng nhập: đăng ký / đăng nhập, nạp và lưu file save, tự lưu, bắt đầu / kết thúc phiên
// (tính offline + sâu + nhiệm vụ ngày do core/GameManager làm).
// Không có giao diện: kết quả trả về dưới dạng SessionResult, MainWindow hiện lỗi lên AuthOverlay.
// Dữ liệu người dùng nằm trong <AppData>/PlantGame/accounts và /saves.
#include <QObject>
#include <QString>
#include "core/AuthManager.h"
#include "ui/QtPasswordHasher.h"

namespace pg { class Player; }

namespace ui {

struct SessionResult {
    bool    ok = false;
    QString error;                  // chỉ có nghĩa khi ok == false: câu báo lỗi cho người chơi
};

class SessionController : public QObject {
public:
    explicit SessionController(pg::Player& player, QObject* parent = nullptr);

    pg::AuthManager&      auth() { return m_authManager; }   // PlayerProfile dùng để đổi mật khẩu / tên
    bool                  inGame() const { return m_inGame; }
    const QString&        userKey() const { return m_userKey; }   // tên đăng nhập viết thường, rỗng = chưa đăng nhập

    // Đăng ký: tạo tài khoản + ván mới (1 slot với cây khởi đầu đã chọn, vài bao phân) + ghi file save đầu tiên.
    SessionResult signUp(const QString& user, const QString& pass, const QString& starterId);
    // Đăng nhập: kiểm tra mật khẩu rồi nạp save vào Player (file hỏng thì Player hiện tại không bị đổi).
    SessionResult logIn(const QString& user, const QString& pass);

    void beginPlaying();            // vào game: offline + sâu + nhiệm vụ ngày (gọi sau signUp / logIn thành công)
    bool endSession();              // thoát phiên: chốt offline, lưu, dừng tick + tự lưu. Trả về false nếu ghi file lỗi.

    bool save();                    // false nếu chưa đăng nhập hoặc ghi file lỗi
    bool autosaveDue();             // gọi mỗi giây từ onTick: true khi đã đủ kAutosaveTicks giây (nên save())
    bool refreshDailyQuests();      // true nếu vừa sang ngày mới và có nhiệm vụ mới

    // Đã đổi username: ghi save sang tên mới rồi mới xoá save cũ (ghi lỗi thì giữ nguyên save cũ).
    bool renameUser(const QString& oldKey, const QString& newKey);

private:
    QString savePath(const QString& userKey) const;

    pg::Player&      m_player;
    // m_hasher phải khai báo TRƯỚC m_authManager: AuthManager giữ tham chiếu tới nó
    QtPasswordHasher m_hasher;
    pg::AuthManager  m_authManager;
    QString          m_userKey;
    bool             m_inGame = false;
    int              m_autosaveTicks = 0;
};

} // namespace ui
