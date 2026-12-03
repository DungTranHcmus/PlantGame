#include "AuthOverlay.h"
#include "PixelTheme.h"
#include "PixelWidgets.h"
#include "core/PlantFactory.h"
#include <QButtonGroup>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace ui {
using namespace theme;

namespace {

QLabel* label(const QString& text, int px, const QColor& color, Qt::Alignment al = Qt::AlignCenter,
              bool bold = true) {
    auto* l = new QLabel(text);
    l->setFont(theme::font(px, bold));
    l->setAlignment(al);
    l->setWordWrap(true);
    l->setStyleSheet(QStringLiteral("color:%1;background:transparent;").arg(color.name()));
    return l;
}

QLineEdit* field(const QString& placeholder, bool password = false) {
    auto* e = new QLineEdit;
    e->setPlaceholderText(placeholder);
    e->setFont(theme::font(14, true));
    e->setMinimumHeight(40);
    e->setMaxLength(32);
    if (password) e->setEchoMode(QLineEdit::Password);
    e->setStyleSheet(QStringLiteral(
        "QLineEdit{background:#F4FFF9;color:#1D4D3C;border:3px solid #1F6F55;padding:2px 8px;"
        "selection-background-color:#1F9A73;selection-color:white;}"
        "QLineEdit:focus{border-color:#1F9A73;background:white;}"));
    return e;
}

QLabel* errorLabel() {
    auto* l = label(QString(), 12, QColor(0xC0, 0x39, 0x4F));
    l->setMinimumHeight(18);
    return l;
}

// Nhan chu nghieng (dong credit)
QLabel* italicLabel(const QString& text, int px, const QColor& color) {
    auto* l = label(text, px, color);
    QFont f = l->font();
    f.setItalic(true);
    l->setFont(f);
    return l;
}

// Logo (anh mem, khong phai pixel-art nen scale muot)
QLabel* logoLabel(int width) {
    auto* l = new QLabel;
    l->setAlignment(Qt::AlignCenter);
    l->setStyleSheet(QStringLiteral("background:transparent;"));
    const QPixmap pm(QStringLiteral(":/assets/ui/logo.png"));
    if (!pm.isNull()) l->setPixmap(pm.scaledToWidth(width, Qt::SmoothTransformation));
    return l;
}

// Trang chung: ten game + tieu de, tra ve layout de them noi dung.
// showCredit: them dong "A project of group 8" (chi o trang Welcome)
QVBoxLayout* pageSkeleton(QWidget* page, const QString& title, bool showCredit = false) {
    auto* v = new QVBoxLayout(page);
    v->setContentsMargins(6, 4, 6, 4);
    v->setSpacing(10);
    v->addWidget(label(QStringLiteral("Virtual Garden Simulator"), 15, kOutline));
    if (showCredit) {
        v->addWidget(italicLabel(QStringLiteral("A project of group 8"), 11, kHeaderGreen.darker(110)));
        v->addSpacing(4);
    }
    v->addWidget(label(title, showCredit ? 28 : 24, kText));
    return v;
}

} // namespace

AuthOverlay::AuthOverlay(QWidget* parent) : QWidget(parent) {
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);

    auto* card = new PixelPanel;
    card->setFill(kPanelPale);
    card->setFixedWidth(380);

    m_pages = new QStackedWidget;
    m_pages->addWidget(buildWelcomePage());   // 0
    m_pages->addWidget(buildLoginPage());     // 1
    m_pages->addWidget(buildSignupPage());    // 2
    card->body()->addWidget(m_pages);

    outer->addWidget(card, 0, Qt::AlignCenter);
    reset();
}

void AuthOverlay::reset() {
    for (QLineEdit* e : {m_loginUser, m_loginPass, m_signUser, m_signPass, m_signPass2}) e->clear();
    m_loginError->clear();
    m_signError->clear();
    m_pages->setCurrentIndex(0);
}

void AuthOverlay::showError(const QString& message) {
    (m_pages->currentIndex() == 2 ? m_signError : m_loginError)->setText(message);
}

void AuthOverlay::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), QColor(0, 0, 0, 105));   // lam toi man hinh phia sau
}

QWidget* AuthOverlay::buildWelcomePage() {
    auto* page = new QWidget;
    auto* v = pageSkeleton(page, QStringLiteral("Welcome!"), true);
    v->addSpacing(4);
    v->addWidget(logoLabel(300));
    v->addSpacing(14);   // dong huong dan nam duoi logo, cach ra mot chut
    v->addWidget(label(QStringLiteral("Log in or create an account to continue."), 13, kText.lighter(130)));
    v->addSpacing(6);

    auto* login = new PixelButton(QStringLiteral("Log in"), PixelButton::Style::Primary);
    auto* signup = new PixelButton(QStringLiteral("Sign up"), PixelButton::Style::Secondary);
    v->addWidget(login);
    v->addWidget(signup);
    connect(login,  &QAbstractButton::clicked, this, [this] { m_pages->setCurrentIndex(1); m_loginUser->setFocus(); });
    connect(signup, &QAbstractButton::clicked, this, [this] { m_pages->setCurrentIndex(2); m_signUser->setFocus(); });
    return page;
}

QWidget* AuthOverlay::buildLoginPage() {
    auto* page = new QWidget;
    auto* v = pageSkeleton(page, QStringLiteral("Log in"));
    m_loginUser = field(QStringLiteral("Username"));
    m_loginPass = field(QStringLiteral("Password"), true);
    m_loginError = errorLabel();
    v->addWidget(m_loginUser);
    v->addWidget(m_loginPass);
    v->addWidget(m_loginError);

    auto* ok = new PixelButton(QStringLiteral("Log in"), PixelButton::Style::Primary);
    auto* back = new PixelButton(QStringLiteral("Back"), PixelButton::Style::Secondary);
    v->addWidget(ok);
    v->addWidget(back);

    connect(ok, &QAbstractButton::clicked, this, &AuthOverlay::submitLogin);
    connect(m_loginUser, &QLineEdit::returnPressed, m_loginPass, qOverload<>(&QWidget::setFocus));
    connect(m_loginPass, &QLineEdit::returnPressed, this, &AuthOverlay::submitLogin);
    connect(back, &QAbstractButton::clicked, this, [this] { m_loginError->clear(); m_pages->setCurrentIndex(0); });
    return page;
}

QWidget* AuthOverlay::buildSignupPage() {
    auto* page = new QWidget;
    auto* v = pageSkeleton(page, QStringLiteral("Sign up"));
    m_signUser  = field(QStringLiteral("Username"));
    m_signPass  = field(QStringLiteral("Password"), true);
    m_signPass2 = field(QStringLiteral("Confirm password"), true);
    v->addWidget(m_signUser);
    v->addWidget(m_signPass);
    v->addWidget(m_signPass2);

    // Chon hat khoi dau (theo thiet ke: 1 cay thu hoach 1 lan hoac 1 cay hai trai)
    v->addWidget(label(QStringLiteral("Pick your first seed"), 13, kText));
    auto* row = new QHBoxLayout;
    row->setSpacing(12);
    row->addStretch(1);
    m_starterGroup = new QButtonGroup(this);
    m_starterGroup->setExclusive(true);
    struct Starter { const char* id; const char* title; };
    const Starter starters[] = {{pg::starterCropId(), "Radish"}, {pg::starterFruitId(), "Tomato"}};
    int idx = 0;
    for (const Starter& s : starters) {
        auto* b = new PixelButton(QString::fromLatin1(s.title), PixelButton::Style::Card);
        b->setCheckable(true);
        b->setFixedSize(128, 128);
        b->setHeaderColor(idx == 0 ? kHeaderGreen : kHeaderOrange);
        b->setProperty("speciesId", QString::fromLatin1(s.id));
        if (const pg::SpeciesInfo* info = pg::PlantFactory::find(s.id))        // hinh cay truong thanh
            b->setPixmap(QPixmap(QString::fromStdString(pg::framePath(*info, info->frameCount - 1))));
        if (idx == 0) b->setChecked(true);
        m_starterGroup->addButton(b, idx++);
        row->addWidget(b);
    }
    row->addStretch(1);
    v->addLayout(row);

    m_signError = errorLabel();
    v->addWidget(m_signError);
    auto* ok = new PixelButton(QStringLiteral("Create account"), PixelButton::Style::Primary);
    auto* back = new PixelButton(QStringLiteral("Back"), PixelButton::Style::Secondary);
    v->addWidget(ok);
    v->addWidget(back);

    connect(ok, &QAbstractButton::clicked, this, &AuthOverlay::submitSignup);
    connect(m_signPass2, &QLineEdit::returnPressed, this, &AuthOverlay::submitSignup);
    connect(back, &QAbstractButton::clicked, this, [this] { m_signError->clear(); m_pages->setCurrentIndex(0); });
    return page;
}

void AuthOverlay::submitLogin() {
    const QString u = m_loginUser->text().trimmed();
    const QString p = m_loginPass->text();
    if (u.isEmpty() || p.isEmpty()) { m_loginError->setText(QStringLiteral("Enter username and password.")); return; }
    m_loginError->clear();
    emit loginSubmitted(u, p);
}

void AuthOverlay::submitSignup() {
    const QString u = m_signUser->text().trimmed();
    const QString p = m_signPass->text();
    if (u.isEmpty() || p.isEmpty())  { m_signError->setText(QStringLiteral("Enter username and password.")); return; }
    if (p != m_signPass2->text())    { m_signError->setText(QStringLiteral("Passwords do not match.")); return; }
    m_signError->clear();
    const QAbstractButton* sel = m_starterGroup->checkedButton();
    emit signupSubmitted(u, p, sel ? sel->property("speciesId").toString() : QString::fromLatin1(pg::starterCropId()));
}

} // namespace ui
