#pragma once
#include <QObject>
#include <QPixmap>
#include <QString>

class QLabel;
class QProgressBar;
class QPushButton;
class QWidget;

namespace pg { class Player; class AuthManager; }

namespace ui {

class PlayerProfile : public QObject {
    Q_OBJECT
public:
    PlayerProfile(pg::Player& player, pg::AuthManager& auth, QWidget* host, QObject* parent = nullptr);

    QWidget* buildCard();                       // thẻ profile trên HUD, gọi 1 lần

    void beginSession(const QString& userKey, const QString& password);
    void endSession();
    const QString& userKey() const { return m_userKey; }

    void refresh();                             // tên, level, thanh XP
    void refreshAvatar();
    void setUiScale(double s);

signals:
    void usernameChanged(const QString& oldKey);   // MainWindow nghe để ghi save
    void achievementsRequested();                  // bấm nút Achievements trong popup: MainWindow mở màn Achievements

private:
    QString avatarPath() const;
    QPixmap avatarPixmap(int size) const;
    void    openProfileDialog();                // tên cũ: openAvatarDialog
    void    openAccountDialog();
    void    updateBadge();                      // chấm vàng trên avatar: số thành tích đang chờ nhận thưởng
    bool    changeUsernameFlow(QWidget* parent);

    pg::Player&      m_player;
    pg::AuthManager& m_auth;
    QWidget*         m_host;                    // cửa sổ cha của popup (để thừa hưởng stylesheet)
    double           m_scale = 1.0;
    QString          m_userKey;                 // rỗng = chưa đăng nhập
    QString          m_password;

    QPushButton*  m_avatarBtn = nullptr;
    QLabel*       m_avatarBadge = nullptr;
    int           m_badgeCount = -1, m_badgeSize = -1, m_badgeX = -1;   // lần cập nhật gần nhất (tránh làm lại khi không đổi)
    QLabel*       m_nameLabel = nullptr;
    QLabel*       m_levelLabel = nullptr;
    QProgressBar* m_xpBar = nullptr;
};

} // namespace ui