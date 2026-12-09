#include "PlayerProfile.h"
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QIcon>
#include <QImage>
#include <QImageReader>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>
#include <QProgressBar>
#include <QPushButton>
#include <QStandardPaths>
#include <QVBoxLayout>
#include <algorithm>
#include <vector>
#include "core/AuthManager.h"
#include "core/Config.h"
#include "core/LevelSystem.h"
#include "core/PlantFactory.h"
#include "core/Player.h"
#include "core/Species.h"
#include "ui/CardHelpers.h"
#include "ui/UiScale.h"

namespace ui {

namespace {

QString avatarDir() {
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/avatars";
    QDir().mkpath(dir);
    return dir;
}

// >>> DÁN struct Achievement + achievements() vào đây (xem 3b) <<<
// Achievement: tiến độ lấy thẳng từ dữ liệu người chơi đã có (level, sâu đã bắt, số chậu đã mở),
// đều chỉ tăng chứ không giảm nên không cần lưu thêm gì vào file save.
struct Achievement {
    const char* name;
    const char* desc;
    int         target;
    int       (*value)(const pg::Player&);
};

const std::vector<Achievement>& achievements() {
    static const std::vector<Achievement> list = {
        {"Green Thumb",     "Reach level 5",       5,  [](const pg::Player& p) { return p.progress().level; }},
        {"Master Gardener", "Reach level 10",      10, [](const pg::Player& p) { return p.progress().level; }},
        {"Bug Catcher",     "Catch 10 bugs",       10, [](const pg::Player& p) { return p.bugsCaught(); }},
        {"Bug Hunter",      "Catch 50 bugs",       50, [](const pg::Player& p) { return p.bugsCaught(); }},
        {"Landowner",       "Unlock 3 pots",       3,  [](const pg::Player& p) { return p.garden().unlockedCount(); }},
        {"Full Garden",     "Unlock all 5 pots",   pg::cfg::kMaxSlots,
                                                       [](const pg::Player& p) { return p.garden().unlockedCount(); }},
    };
    return list;
}
} // namespace

PlayerProfile::PlayerProfile(pg::Player& player, pg::AuthManager& auth, QWidget* host, QObject* parent)
    : QObject(parent), m_player(player), m_auth(auth), m_host(host) {}

void PlayerProfile::beginSession(const QString& userKey, const QString& password) {
    m_userKey = userKey;
    m_password = password;
}

void PlayerProfile::endSession() {
    m_userKey.clear();
    m_password.clear();
}

void PlayerProfile::setUiScale(double s) {
    m_scale = s > 0.0 ? s : 1.0;
    refreshAvatar();
}

QWidget* PlayerProfile::buildCard() {
    Card c = makeCard();
    c.frame->setFixedWidth(272);                 // rộng hơn các thẻ khác như ảnh mẫu
    c.body->setContentsMargins(10, 8, 14, 8);

    auto* row = new QHBoxLayout;
    row->setSpacing(12);

    // Avatar: bấm vào để xem ảnh lớn và đổi ảnh (xem openAvatarDialog)
    m_avatarBtn = new QPushButton;
    m_avatarBtn->setObjectName("avatar");
    m_avatarBtn->setFixedSize(60, 60);
    m_avatarBtn->setCursor(Qt::PointingHandCursor);
    m_avatarBtn->setFocusPolicy(Qt::NoFocus);
    m_avatarBtn->setToolTip("Click to view / change your avatar");
    connect(m_avatarBtn, &QPushButton::clicked, this, &PlayerProfile::openProfileDialog);
    refreshAvatar();
    row->addWidget(m_avatarBtn);

    auto* col = new QVBoxLayout;
    col->setSpacing(6);
    auto* nameRow = new QHBoxLayout;
    nameRow->setSpacing(8);
    m_nameLabel = new QLabel(QString::fromStdString(m_player.username()));
    m_nameLabel->setObjectName("cardTitle");
    m_levelLabel = new QLabel;
    m_levelLabel->setObjectName("levelLabel");   // "Lv 13" nằm sát bên phải tên, chữ thường
    nameRow->addWidget(m_nameLabel);
    nameRow->addWidget(m_levelLabel);
    nameRow->addStretch(1);
    m_xpBar = makeBar("xpBar");
    col->addStretch(1);
    col->addLayout(nameRow);
    col->addWidget(m_xpBar);
    col->addStretch(1);
    row->addLayout(col, 1);

    c.body->addLayout(row);
    return c.frame;
}
void PlayerProfile::refresh() {
    if (!m_nameLabel) return;
    m_nameLabel->setText(QString::fromStdString(m_player.username()));
    const pg::Progress& pr = m_player.progress();
    m_levelLabel->setText(QString("Lv %1").arg(pr.level));
    if (pr.level >= pg::cfg::kMaxLevel) {
        m_xpBar->setRange(0, 1);
        m_xpBar->setValue(1);
        m_xpBar->setFormat("MAX");
    } else {
        m_xpBar->setRange(0, pg::LevelSystem::xpForNext(pr.level));
        m_xpBar->setValue(pr.xp);
        m_xpBar->setFormat("%v / %m XP");
    }
}
// ============================ Avatar người chơi ============================

QString PlayerProfile::avatarPath() const {
    // m_userKey đã được kiểm tra (chữ, số, _) lúc đăng ký nên dùng làm tên file là an toàn
    return avatarDir() + "/" + m_userKey + ".png";
}

QPixmap PlayerProfile::avatarPixmap(int size) const {
    if (!m_userKey.isEmpty()) {
        QPixmap custom(avatarPath());
        if (!custom.isNull())
            return custom.scaled(size, size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    // Chưa có ảnh riêng: dùng avatar mặc định (khung cuối của cây khởi đầu)
    if (const pg::SpeciesInfo* sp = pg::PlantFactory::find(pg::starterCropId())) {
        QPixmap pm(QString::fromStdString(pg::framePath(*sp, sp->frameCount - 1)));
        if (!pm.isNull())
            return pm.scaled(size, size, Qt::KeepAspectRatio, Qt::FastTransformation);
    }
    return {};
}

void PlayerProfile::refreshAvatar() {
    if (!m_avatarBtn) return;
    const int px = std::max(32, m_avatarBtn->width() - 12);   // theo cỡ nút (nút được scale cùng HUD)
    m_avatarBtn->setIcon(QIcon(avatarPixmap(px)));
    m_avatarBtn->setIconSize(QSize(px, px));
}

void PlayerProfile::openAccountDialog() {
    if (m_userKey.isEmpty()) return;   // chỉ xem được khi đã đăng nhập

    QDialog dlg(m_host);
    dlg.setWindowTitle("Account");
    dlg.setMinimumWidth(ui::scaled(440, m_scale));   // rộng ra để các nút không bị cắt chữ
    auto* lay = new QVBoxLayout(&dlg);
    lay->setSpacing(10);

    auto* preview = new QLabel;
    preview->setObjectName("avatarPreview");
    preview->setFixedSize(236, 236);
    preview->setAlignment(Qt::AlignCenter);
    lay->addWidget(preview, 0, Qt::AlignHCenter);

    // Thông tin tài khoản: chỉ đọc. Mật khẩu là bản vừa gõ trong phiên này (file tài khoản chỉ có hash)
    auto* userEdit = new QLineEdit(QString::fromStdString(m_player.username()));
    userEdit->setReadOnly(true);
    auto* passEdit = new QLineEdit(m_password);
    passEdit->setReadOnly(true);
    passEdit->setEchoMode(QLineEdit::Password);
    auto* showBtn = new QPushButton("Show");
    showBtn->setCheckable(true);
    showBtn->setObjectName("smallBtn");
    showBtn->ensurePolished();
    showBtn->setText("Hide");                          // đo cả 2 chữ để nút không đổi cỡ khi bấm
    const int hideW = showBtn->sizeHint().width();
    showBtn->setText("Show");
    showBtn->setMinimumWidth(std::max(hideW, showBtn->sizeHint().width()) + 12);

    auto* userLbl = new QLabel("Username");
    userLbl->setObjectName("statLabel");
    auto* passLbl = new QLabel("Password");
    passLbl->setObjectName("statLabel");
    auto* passRow = new QHBoxLayout;
    passRow->addWidget(passEdit, 1);
    passRow->addWidget(showBtn);
    lay->addWidget(userLbl);
    lay->addWidget(userEdit);
    lay->addWidget(passLbl);
    lay->addLayout(passRow);

    connect(showBtn, &QPushButton::toggled, &dlg, [=](bool on) {
        passEdit->setEchoMode(on ? QLineEdit::Normal : QLineEdit::Password);
        showBtn->setText(on ? "Hide" : "Show");
    });

    auto* changePassBtn = new QPushButton("Change password...");
    lay->addWidget(changePassBtn);

    auto* uploadBtn = new QPushButton("Upload image...");
    auto* resetBtn  = new QPushButton("Use default");
    auto* closeBtn  = new QPushButton("Close");
    lay->addWidget(uploadBtn);
    lay->addWidget(resetBtn);
    lay->addWidget(closeBtn);

    auto refreshUi = [&] {
        preview->setPixmap(avatarPixmap(220));
        resetBtn->setEnabled(QFile::exists(avatarPath()));   // chưa có ảnh riêng thì không cần nút này
        refreshAvatar();                                      // thẻ profile đổi theo ngay
    };
    refreshUi();

    connect(uploadBtn, &QPushButton::clicked, &dlg, [&] {
        const QString file = QFileDialog::getOpenFileName(
            &dlg, "Choose an avatar image",
            QStandardPaths::writableLocation(QStandardPaths::PicturesLocation),
            "Images (*.png *.jpg *.jpeg *.bmp *.gif *.webp);;All files (*)");
        if (file.isEmpty()) return;                           // người chơi bấm Cancel

        QImageReader reader(file);
        reader.setAutoTransform(true);                        // xoay đúng chiều ảnh chụp từ điện thoại
        QImage img = reader.read();
        if (img.isNull()) {
            QMessageBox::warning(&dlg, "Avatar", "Could not read this image:\n" + reader.errorString());
            return;
        }
        // Cắt vuông ở giữa rồi thu về 256x256 để avatar luôn nhẹ và không bị méo
        const int side = std::min(img.width(), img.height());
        img = img.copy((img.width() - side) / 2, (img.height() - side) / 2, side, side)
                 .scaled(256, 256, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        if (!img.save(avatarPath(), "PNG")) {
            QMessageBox::warning(&dlg, "Avatar", "Could not save the avatar.");
            return;
        }
        refreshUi();
    });

    connect(resetBtn, &QPushButton::clicked, &dlg, [&] {
        QFile::remove(avatarPath());
        refreshUi();
    });
    connect(changePassBtn, &QPushButton::clicked, &dlg, [&] {
        bool ok = false;
        const QString oldPw = QInputDialog::getText(&dlg, "Change password", "Current password:",
                                                    QLineEdit::Password, {}, &ok);
        if (!ok) return;
        const QString newPw = QInputDialog::getText(&dlg, "Change password", "New password (6-64 characters):",
                                                    QLineEdit::Password, {}, &ok);
        if (!ok) return;
        switch (m_auth.changePassword(m_userKey.toStdString(), oldPw.toStdString(), newPw.toStdString())) {
            case pg::AuthResult::Ok:
                m_password = newPw;
                passEdit->setText(newPw);
                QMessageBox::information(&dlg, "Password", "Password changed.");
                break;
            case pg::AuthResult::WrongPassword:
                QMessageBox::warning(&dlg, "Password", "Current password is wrong.");
                break;
            default:
                QMessageBox::warning(&dlg, "Password", "New password must be 6-64 characters.");
                break;
        }
    });
    connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);

    dlg.exec();
}

// Đổi username (gọi từ cây viết trong popup profile). Không hỏi lại mật khẩu: dùng mật khẩu của phiên đăng nhập.
// Trả về true nếu đã đổi xong.
bool PlayerProfile::changeUsernameFlow(QWidget* parent) {
    if (m_userKey.isEmpty()) return false;

    bool ok = false;
    const QString typed = QInputDialog::getText(parent, "Change username",
                                                "New username (3-20 letters, digits or _):",
                                                QLineEdit::Normal, QString::fromStdString(m_player.username()), &ok)
                              .trimmed();
    if (!ok || typed.isEmpty()) return false;
    const QString& pw = m_password;           // mật khẩu đã gõ lúc đăng nhập, khỏi hỏi lại

    const QString oldKey = m_userKey;
    const QString newKey = typed.toLower();           // tài khoản không phân biệt hoa thường
    switch (m_auth.changeUsername(oldKey.toStdString(), newKey.toStdString(), pw.toStdString())) {
        case pg::AuthResult::Ok: break;
        case pg::AuthResult::WrongPassword:
            QMessageBox::warning(parent, "Username", "Password is wrong.");
            return false;
        case pg::AuthResult::UsernameTaken:
            QMessageBox::warning(parent, "Username", "This username is already taken.");
            return false;
        default:
            QMessageBox::warning(parent, "Username", "Username must be 3-20 letters, digits or _.");
            return false;
    }

       m_player.setUsername(typed.toStdString());
    if (newKey != oldKey) {
        const QString oldAvatar = avatarPath();      // lấy đường dẫn avatar cũ TRƯỚC khi đổi key
        m_userKey = newKey;
        if (QFile::exists(oldAvatar)) QFile::rename(oldAvatar, avatarPath());
    }
    refresh();
    emit usernameChanged(oldKey);                    // MainWindow ghi save mới, xoá save cũ
    QMessageBox::information(parent, "Username", "Username changed.");
    return true;
}

// Icon cây viết (vẽ bằng code)
static QIcon pencilIcon(const QColor& color) {
    QPixmap pm(36, 36);                              // vẽ 2x cho nét mịn
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(color, 6, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(14, 22), QPointF(26, 10));    // thân bút
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawPolygon(QPolygonF({QPointF(6, 31), QPointF(8, 22), QPointF(15, 29)}));   // đầu bút
    return QIcon(pm);
}

// Avatar cắt tròn + viền, dùng cho popup profile
static QPixmap roundAvatar(const QPixmap& src, int size) {
    QPixmap out(size, size);
    out.fill(Qt::transparent);
    QPainter p(&out);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    QPainterPath clip;
    clip.addEllipse(0, 0, size, size);
    p.setClipPath(clip);
    p.fillRect(out.rect(), QColor(255, 255, 255));
    if (!src.isNull()) {
        const QPixmap sc = src.scaled(size, size, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        p.drawPixmap((size - sc.width()) / 2, (size - sc.height()) / 2, sc);
    }
    p.setClipping(false);
    p.setPen(QPen(QColor("#2e5d46"), 4));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(2, 2, size - 4, size - 4);
    return out;
}

// Bấm avatar: popup profile (banner + avatar + tên) với 2 nút: Account / Achievements
void PlayerProfile::openProfileDialog() {
    if (m_userKey.isEmpty()) return;   // chỉ mở được khi đã đăng nhập

    constexpr int kHeader = 44, kBanner = 84, kAvatar = 88, kInfoRow = 56;
    const int kW = ui::scaled(470, m_scale);     // rộng hơn để nút "Achievements (n/m)" không bị cắt chữ, theo cỡ chữ đã scale

    QDialog dlg(m_host);
    dlg.setObjectName("profileDlg");
    dlg.setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    dlg.setFixedWidth(kW);

    auto* lay = new QVBoxLayout(&dlg);
    lay->setContentsMargins(3, 0, 3, 14);           // 3px chừa chỗ cho viền
    lay->setSpacing(0);

    // --- Thanh tiêu đề: "Account info" + nút X ---
    auto* header = new QHBoxLayout;
    header->setContentsMargins(16, 0, 10, 0);
    auto* title = new QLabel("Account info");
    title->setObjectName("profileTitle");
    auto* closeX = new QPushButton(QString::fromUtf8("\xE2\x9C\x95"));
    closeX->setObjectName("closeX");
    closeX->setCursor(Qt::PointingHandCursor);
    closeX->setFocusPolicy(Qt::NoFocus);
    closeX->setFixedSize(30, 30);
    header->addWidget(title);
    header->addStretch(1);
    header->addWidget(closeX);
    auto* headerW = new QWidget;
    headerW->setFixedHeight(kHeader);
    headerW->setLayout(header);
    lay->addWidget(headerW);

    // --- Banner: cắt từ ảnh nền màn chơi (không có thì dùng màu xanh) ---
    auto* banner = new QLabel;
    banner->setFixedSize(kW - 6, kBanner);
    QPixmap bg(QStringLiteral(":/assets/ui/bg_play.png"));
    if (!bg.isNull()) {
        QPixmap sc = bg.scaledToWidth(kW - 6, Qt::SmoothTransformation);
        banner->setPixmap(sc.copy(0, 0, kW - 6, kBanner));
    } else {
        banner->setStyleSheet("background:#7FD1B0;");
    }
    lay->addWidget(banner);

    // --- Hàng tên + level (bên phải avatar) ---
    auto* info = new QVBoxLayout;
    info->setContentsMargins(16 + kAvatar + 12, 6, 16, 0);
    info->setSpacing(0);
    auto* nameLbl = new QLabel(QString::fromStdString(m_player.username()));
    nameLbl->setObjectName("profileName");
    auto* lvLbl = new QLabel(QString("Level %1").arg(m_player.progress().level));
    lvLbl->setObjectName("hint");
    auto* editBtn = new QPushButton;
    editBtn->setObjectName("editNameBtn");
    editBtn->setIcon(pencilIcon(QColor("#2e5d46")));
    editBtn->setIconSize(QSize(18, 18));
    editBtn->setFixedSize(26, 26);
    editBtn->setCursor(Qt::PointingHandCursor);
    editBtn->setFocusPolicy(Qt::NoFocus);
    editBtn->setToolTip("Change username");
    auto* nameRow = new QHBoxLayout;
    nameRow->setSpacing(6);
    nameRow->addWidget(nameLbl);
    nameRow->addWidget(editBtn);
    nameRow->addStretch(1);
    info->addLayout(nameRow);
    info->addWidget(lvLbl);
    auto* infoW = new QWidget;
    infoW->setFixedHeight(kInfoRow);
    infoW->setLayout(info);
    lay->addWidget(infoW);

    // Avatar nằm đè lên mép dưới banner
    auto* avatarLbl = new QLabel(&dlg);
    avatarLbl->setFixedSize(kAvatar, kAvatar);
    avatarLbl->move(16, kHeader + kBanner - kAvatar / 2);
    avatarLbl->setAttribute(Qt::WA_TranslucentBackground);
    auto refreshPopupAvatar = [&] { avatarLbl->setPixmap(roundAvatar(avatarPixmap(kAvatar * 2), kAvatar)); };
    refreshPopupAvatar();
    avatarLbl->raise();

    // --- 2 nút: Account | Achievements ---
    int done = 0;
    for (const Achievement& a : achievements())
        if (a.value(m_player) >= a.target) ++done;

    auto* accountBtn = new QPushButton("Account");
    accountBtn->setObjectName("profileBtn");
    accountBtn->setCursor(Qt::PointingHandCursor);
    accountBtn->setFocusPolicy(Qt::NoFocus);
    auto* achBtn = new QPushButton(QString("Achievements (%1/%2)").arg(done).arg(static_cast<int>(achievements().size())));
    achBtn->setObjectName("profileAchBtn");          // màu vàng riêng (xem stylesheet)
    achBtn->setCursor(Qt::PointingHandCursor);
    achBtn->setFocusPolicy(Qt::NoFocus);

    auto* btnRow = new QHBoxLayout;
    btnRow->setContentsMargins(14, 8, 14, 0);
    btnRow->setSpacing(10);
    btnRow->addWidget(accountBtn, 1);
    btnRow->addWidget(achBtn, 1);
    lay->addLayout(btnRow);

    connect(closeX, &QPushButton::clicked, &dlg, &QDialog::accept);
    connect(accountBtn, &QPushButton::clicked, &dlg, [&] {
        openAccountDialog();                         // username / password như cũ
        refreshPopupAvatar();                        // lỡ đổi ảnh bên trong thì cập nhật luôn
    });
    connect(achBtn, &QPushButton::clicked, &dlg, [&] { openAchievementDialog(); });
    connect(editBtn, &QPushButton::clicked, &dlg, [&] {
        if (changeUsernameFlow(&dlg))
            nameLbl->setText(QString::fromStdString(m_player.username()));
    });

    dlg.exec();
}
// ============================ Achievement ============================

void PlayerProfile::openAchievementDialog() {
    QDialog dlg(m_host);
    dlg.setWindowTitle("Achievements");
    dlg.setMinimumWidth(340);
    auto* lay = new QVBoxLayout(&dlg);
    lay->setSpacing(8);

    for (const Achievement& a : achievements()) {
        const int cur = a.value(m_player);
        const bool done = cur >= a.target;

        Card c = makeCard();
        c.body->setSpacing(4);
        QString title = a.name;
        if (done) title += "  -  Completed!";
        auto* name = new QLabel(title);
        name->setObjectName("cardTitle");
        auto* desc = new QLabel(a.desc);
        desc->setObjectName("hint");
        auto* bar = makeBar("achBar");
        bar->setRange(0, a.target);
        bar->setValue(std::min(cur, a.target));
        bar->setFormat("%v / %m");
        c.body->addWidget(name);
        c.body->addWidget(desc);
        c.body->addWidget(bar);
        lay->addWidget(c.frame);
    }

    auto* closeBtn = new QPushButton("Close");
    connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
    lay->addWidget(closeBtn);
    dlg.exec();
}
} // namespace ui
