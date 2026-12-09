#include "BugHuntOverlay.h"
#include "PixelTheme.h"
#include "PixelWidgets.h"
#include "core/Clock.h"
#include "core/Player.h"
#include <QHBoxLayout>
#include <QImage>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>
#include "SoundManager.h"
namespace ui {
using namespace theme;

namespace {

// ---------- Sprite sau 12x12 ve bang chuoi ky tu (cung kieu voi PixelIcons.cpp) ----------
// Moi ky tu la 1 mau (kBugPalette), dau "." la trong suot. Muon doi hinh: sua chuoi o day.
struct PaletteEntry { char key; unsigned rgb; };
const PaletteEntry kBugPalette[] = {
    {'k', 0x1D4D3C}, {'g', 0x3FAE5A}, {'G', 0x9BE58F}, {'o', 0xF08A24}, {'O', 0xFFB86B},
    {'w', 0xFFFFFF}, {'n', 0x8A5A2B}, {'N', 0xC58B4E}, {'r', 0xE8587A}, {'y', 0xF5C518},
};

const char* const kCaterpillar[12] = {   // nhin ngang, dau quay sang phai
    "............",
    "............",
    "............",
    ".kk..kk..kk.",
    "kGgkkGgkkOok",
    "kggkkggkkowk",
    "kggkkggkkook",
    ".kk..kk..kk.",
    ".k.k.k.k.k..",
    "............",
    "............",
    "............",
};
const char* const kBeetle[12] = {        // nhin tu tren xuong, dau o phia tren
    "............",
    "..k......k..",
    "...k.kk.k...",
    "....knnk....",
    "..kkknnkkk..",
    ".knnNnnNnnk.",
    "knnnNnnNnnnk",
    "knnnNnnNnnnk",
    "knnnNnnNnnnk",
    ".knnnnnnnnk.",
    "..kkkkkkkk..",
    "............",
};
const char* const kLadybug[12] = {
    "............",
    "............",
    "....kkkk....",
    "...kkkkkk...",
    "..krrrkrrrk.",
    ".krkrrkrrkrk",
    ".krrrrkrrrrk",
    ".krrkrkrkrrk",
    ".krrrrkrrrrk",
    "..krrrkrrrk.",
    "...kkkkkkk..",
    "............",
};

unsigned colorOf(char c) {
    for (const PaletteEntry& e : kBugPalette) if (e.key == c) return e.rgb;
    return 0xFF00FF;
}

// swapA/swapB: doi mau (dung de tao sau vang tu hinh bo canh cung)
QPixmap buildSprite(const char* const rows[12], char fromA = 0, char toA = 0, char fromB = 0, char toB = 0) {
    QImage img(12, 12, QImage::Format_ARGB32);
    img.fill(Qt::transparent);
    for (int y = 0; y < 12; ++y)
        for (int x = 0; x < 12; ++x) {
            char c = rows[y][x];
            if (c == '.') continue;
            if (fromA && c == fromA) c = toA;
            else if (fromB && c == fromB) c = toB;
            img.setPixel(x, y, 0xFF000000u | colorOf(c));
        }
    return QPixmap::fromImage(img);
}

const QPixmap& sprite(pg::BugKind kind) {
    static const QPixmap caterpillar = buildSprite(kCaterpillar);
    static const QPixmap beetle      = buildSprite(kBeetle);
    static const QPixmap ladybug     = buildSprite(kLadybug);
    static const QPixmap golden      = buildSprite(kBeetle, 'n', 'y', 'N', 'w');
    switch (kind) {
        case pg::BugKind::Caterpillar: return caterpillar;
        case pg::BugKind::Beetle:      return beetle;
        case pg::BugKind::Ladybug:     return ladybug;
        case pg::BugKind::Golden:      return golden;
    }
    return caterpillar;
}

QLabel* makeLabel(const QString& text, int px, const QColor& color, Qt::Alignment al = Qt::AlignCenter) {
    auto* l = new QLabel(text);
    l->setFont(theme::font(px, true));
    l->setAlignment(al);
    l->setWordWrap(true);
    l->setStyleSheet(QStringLiteral("color:%1;background:transparent;").arg(color.name()));
    return l;
}

PixelButton* makeButton(const QString& text, PixelButton::Style style) {
    auto* b = new PixelButton(text, style);
    b->setFixedHeight(42);
    b->setFocusPolicy(Qt::NoFocus);          // de phim Esc luon ve overlay
    return b;
}

} // namespace

// ============================ HuntField: san choi ============================
// Chi ve va chuyen cu bam sang toa do san (don vi = chieu cao san). Khong chua luat choi.
class HuntField : public QWidget {
public:
    explicit HuntField(const pg::BugHunt& game, QWidget* parent = nullptr)
        : QWidget(parent), m_game(game) {
        setFixedSize(576, 360);              // ti le 16:10 = kHuntFieldW : kHuntFieldH
        setCursor(Qt::CrossCursor);
    }

    std::function<void(const QPointF&)> onTap;

    void addPop(const QPointF& fieldPos, const QString& text, const QColor& color) {
        m_pops.push_back({fieldPos, text, color, 0.0});
    }
    void clearPops() { m_pops.clear(); }
    void advance(double dt) {
        for (Pop& p : m_pops) p.age += dt;
        m_pops.erase(std::remove_if(m_pops.begin(), m_pops.end(),
                                    [](const Pop& p) { return p.age >= kPopLife; }),
                     m_pops.end());
    }

protected:
    void mousePressEvent(QMouseEvent* e) override {
        if (e->button() != Qt::LeftButton || !onTap) return;
        const double s = scale();
        onTap(QPointF(e->position().x() / s, e->position().y() / s));
    }

    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        const double s = scale();

        // co: nen xanh + vai bui co dat theo toa do co dinh (khong nhap nhay)
        p.fillRect(rect(), QColor(0x8F, 0xD2, 0x7A));
        for (int gy = 0; gy < 11; ++gy)
            for (int gx = 0; gx < 17; ++gx) {
                const quint32 h = static_cast<quint32>(gx * 73856093) ^ static_cast<quint32>(gy * 19349663);
                if (h % 4 != 0) continue;
                const int x = gx * 36 + static_cast<int>(h % 20);
                const int y = gy * 36 + static_cast<int>((h >> 8) % 20);
                p.fillRect(x, y, 3, 7, QColor(0x6D, 0xB8, 0x5A));
                p.fillRect(x + 6, y + 3, 3, 4, QColor(0x6D, 0xB8, 0x5A));
            }

        p.setRenderHint(QPainter::SmoothPixmapTransform, false);   // giu pixel vuong
        for (const auto& up : m_game.bugs()) {
            const pg::Bug& b = *up;
            if (b.lifeLeft() < 0.6 && static_cast<int>(b.lifeLeft() * 12) % 2 == 0) continue;   // sap bien mat: nhap nhay
            const QPointF c(b.x() * s, b.y() * s);
            const double r = b.radius() * s;

            p.setPen(Qt::NoPen);
            if (b.kind() == pg::BugKind::Golden) {                 // vang: co quang
                p.setBrush(QColor(255, 235, 90, 95));
                p.drawEllipse(c, r * 1.55, r * 1.55);
            }
            p.setBrush(QColor(0, 0, 0, 38));                       // bong do duoi bung
            p.drawEllipse(c + QPointF(0, r * 0.85), r * 0.8, r * 0.25);

            p.save();
            p.translate(c);
            if (b.kind() == pg::BugKind::Caterpillar) {
                if (b.vx() < 0) p.scale(-1, 1);                    // sau bo: lat theo huong di
            } else {
                p.rotate(std::atan2(b.vy(), b.vx()) * 180.0 / 3.14159265358979 + 90.0);   // dau huong ve phia di
            }
            p.drawPixmap(QRectF(-r, -r, 2 * r, 2 * r), sprite(b.kind()), QRectF(0, 0, 12, 12));
            p.restore();
        }

        // chu bay len: +3, -3, miss
        p.setFont(theme::font(20, true));
        for (const Pop& pop : m_pops) {
            const double t = pop.age / kPopLife;
            const QRectF box(pop.pos.x() * s - 50, pop.pos.y() * s - 34 - t * 36, 100, 30);
            p.setOpacity(1.0 - t * t);
            p.setPen(kOutline);                                    // vien chu cho de doc tren nen co
            for (int dx = -2; dx <= 2; dx += 2)
                for (int dy = -2; dy <= 2; dy += 2)
                    if (dx || dy) p.drawText(box.translated(dx, dy), Qt::AlignCenter, pop.text);
            p.setPen(pop.color);
            p.drawText(box, Qt::AlignCenter, pop.text);
        }
        p.setOpacity(1.0);

        p.setPen(QPen(kOutline, 4));
        p.setBrush(Qt::NoBrush);
        p.drawRect(rect().adjusted(2, 2, -2, -2));
    }

private:
    struct Pop { QPointF pos; QString text; QColor color; double age; };
    static constexpr double kPopLife = 0.8;

    double scale() const { return height() / pg::cfg::kHuntFieldH; }

    const pg::BugHunt& m_game;
    std::vector<Pop> m_pops;
};

// ============================ BugHuntOverlay ============================

BugHuntOverlay::BugHuntOverlay(const pg::Player& player, QWidget* parent)
    : QWidget(parent), m_player(player) {
    setFocusPolicy(Qt::StrongFocus);

    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);

    auto* card = new PixelPanel;
    card->setHeader(QStringLiteral("Bug Hunt"), kHeaderGreen, QStringLiteral("bug"));
    card->setFill(kPanelPale);
    card->setFixedWidth(640);

    m_pages = new QStackedWidget;
    m_pages->addWidget(buildIntroPage());    // kIntro
    m_pages->addWidget(buildPlayPage());     // kPlay
    m_pages->addWidget(buildResultPage());   // kResult
    card->body()->addWidget(m_pages);
    outer->addWidget(card, 0, Qt::AlignCenter);

    m_timer.setInterval(16);                 // ~60 khung hinh/giay, chi chay khi overlay dang hien
    connect(&m_timer, &QTimer::timeout, this, &BugHuntOverlay::tick);
}

QWidget* BugHuntOverlay::buildIntroPage() {
    auto* page = new QWidget;
    auto* v = new QVBoxLayout(page);
    v->setContentsMargins(6, 4, 6, 4);
    v->setSpacing(8);

    v->addWidget(makeLabel(QStringLiteral("Tap the bugs before they escape! You have 30 seconds."), 17, kText));

    struct Row { pg::BugKind kind; const char* text; };
    const Row rows[] = {
        {pg::BugKind::Caterpillar, "Caterpillar   +1"},
        {pg::BugKind::Beetle,      "Beetle (fast)   +3"},
        {pg::BugKind::Golden,      "Golden bug (rare)   +10"},
        {pg::BugKind::Ladybug,     "Ladybug is a friend!   -3 if you tap it"},
    };
    for (const Row& r : rows) {
        auto* holder = new QWidget;
        holder->setFixedWidth(420);
        auto* h = new QHBoxLayout(holder);
        h->setContentsMargins(0, 0, 0, 0);
        h->setSpacing(12);
        auto* icon = new QLabel;
        icon->setPixmap(sprite(r.kind).scaled(36, 36, Qt::KeepAspectRatio, Qt::FastTransformation));
        icon->setFixedSize(36, 36);
        icon->setStyleSheet(QStringLiteral("background:transparent;"));
        h->addWidget(icon);
        h->addWidget(makeLabel(QString::fromLatin1(r.text), 15, kText, Qt::AlignLeft | Qt::AlignVCenter), 1);
        v->addWidget(holder, 0, Qt::AlignHCenter);
    }

    v->addWidget(makeLabel(QStringLiteral("Catch 5 in a row to raise your combo multiplier (up to x3). A miss resets it."),
                           13, kText));
    m_cooldown = makeLabel(QString(), 16, kOutline);
    v->addWidget(m_cooldown);

    m_startBtn = makeButton(QStringLiteral("Start"), PixelButton::Style::Primary);
    auto* close = makeButton(QStringLiteral("Close"), PixelButton::Style::Secondary);
    v->addWidget(m_startBtn);
    v->addWidget(close);
    v->addStretch(1);

    connect(m_startBtn, &QAbstractButton::clicked, this, &BugHuntOverlay::startRound);
    connect(close, &QAbstractButton::clicked, this, &BugHuntOverlay::closeRequested);
    return page;
}

QWidget* BugHuntOverlay::buildPlayPage() {
    auto* page = new QWidget;
    auto* v = new QVBoxLayout(page);
    v->setContentsMargins(6, 4, 6, 4);
    v->setSpacing(6);

    auto* hud = new QHBoxLayout;
    m_time  = makeLabel(QStringLiteral("Time 30"), 18, kText, Qt::AlignLeft | Qt::AlignVCenter);
    m_score = makeLabel(QStringLiteral("Score 0"), 18, kText, Qt::AlignCenter);
    m_combo = makeLabel(QStringLiteral("Combo 0"), 18, kText, Qt::AlignRight | Qt::AlignVCenter);
    hud->addWidget(m_time, 1);
    hud->addWidget(m_score, 1);
    hud->addWidget(m_combo, 1);
    v->addLayout(hud);

    m_field = new HuntField(m_game);
    m_field->onTap = [this](const QPointF& p) { onTap(p); };
    v->addWidget(m_field, 0, Qt::AlignHCenter);

    v->addWidget(makeLabel(QStringLiteral("Esc = finish early (you keep what you caught)"), 12, kText));
    return page;
}

QWidget* BugHuntOverlay::buildResultPage() {
    auto* page = new QWidget;
    auto* v = new QVBoxLayout(page);
    v->setContentsMargins(6, 4, 6, 4);
    v->setSpacing(12);

    m_resultTitle = makeLabel(QStringLiteral("Time's up!"), 28, kText);
    m_resultBody  = makeLabel(QString(), 17, kText);
    auto* collect = makeButton(QStringLiteral("Collect"), PixelButton::Style::Primary);

    v->addStretch(1);
    v->addWidget(m_resultTitle);
    v->addWidget(m_resultBody);
    v->addStretch(1);
    v->addWidget(collect);
    connect(collect, &QAbstractButton::clicked, this, &BugHuntOverlay::collect);
    return page;
}

void BugHuntOverlay::open() {
    m_pages->setCurrentIndex(kIntro);
    m_introTicks = 0;
    refreshCooldown();
}

void BugHuntOverlay::abort() {
    if (m_game.running()) m_game.finishEarly();             // dang choi: ket thuc, giu phan da bat
    if (m_game.finished() && !m_collected) {                // chua kip bam Collect: nhan thuong luon
        m_collected = true;
        emit rewardCollected(m_game.result());
    }
    m_pages->setCurrentIndex(kIntro);
}

void BugHuntOverlay::refreshCooldown() {
    const qint64 secs = m_player.secondsUntilHunt(pg::Clock::nowSeconds());
    if (secs > 0) {
        m_cooldown->setText(QStringLiteral("Next hunt in %1:%2")
                                .arg(secs / 60).arg(secs % 60, 2, 10, QLatin1Char('0')));
        m_startBtn->setEnabled(false);
    } else {
        m_cooldown->setText(QStringLiteral("The garden is full of bugs. Ready!"));
        m_startBtn->setEnabled(true);
    }
}

void BugHuntOverlay::startRound() {
    if (!m_player.canHunt(pg::Clock::nowSeconds())) { refreshCooldown(); return; }
    m_game.start();
    m_collected = false;                                    // co thuong dang cho (tinh den khi bam Collect)
    m_field->clearPops();
    m_pages->setCurrentIndex(kPlay);
    updateHud();
    m_elapsed.restart();
    setFocus();
}

void BugHuntOverlay::tick() {
    const double dt = m_elapsed.restart() / 1000.0;
    const int page = m_pages->currentIndex();
    if (page == kIntro) {
        if (++m_introTicks >= 30) { m_introTicks = 0; refreshCooldown(); }   // dem nguoc cooldown ~2 lan/giay
        return;
    }
    if (page != kPlay) return;

    m_game.update(dt);
    m_field->advance(dt);
    updateHud();
    m_field->update();
    if (m_game.finished()) showResult();
}

void BugHuntOverlay::onTap(const QPointF& pos) {
    if (!m_game.running()) return;
    const pg::TapOutcome o = m_game.tap(pos.x(), pos.y());
    if (o.hit) {
        const bool good = o.points > 0;
        if (good) SoundManager::instance().play(Sfx::Pest);   // chỉ khi đập trúng bọ, không phát khi đập nhầm bạn
        m_field->addPop(QPointF(o.x, o.y),
                        good ? QStringLiteral("+%1").arg(o.points) : QString::number(o.points),
                        good ? QColor(0xFF, 0xF3, 0xA0) : QColor(0xFF, 0x8A, 0x9A));
    } else {
        m_field->addPop(pos, QStringLiteral("miss"), QColor(0xE8, 0xF4, 0xEE));
    }
    updateHud();
}

void BugHuntOverlay::updateHud() {
    m_time->setText(QStringLiteral("Time %1").arg(static_cast<int>(std::ceil(m_game.timeLeft()))));
    m_score->setText(QStringLiteral("Score %1").arg(m_game.score()));
    m_combo->setText(m_game.combo() > 0
                         ? QStringLiteral("Combo %1  x%2").arg(m_game.combo()).arg(m_game.multiplier())
                         : QStringLiteral("Combo 0"));
}

void BugHuntOverlay::showResult() {
    const pg::HuntResult& r = m_game.result();
    m_resultBody->setText(QStringLiteral(
        "Bugs caught: %1  (golden: %2)\n"
        "Best combo: %3\n"
        "Ladybugs tapped: %4\n"
        "Score: %5\n\n"
        "Reward: +%6 coins, +%7 XP")
        .arg(r.caught).arg(r.golden).arg(r.bestCombo).arg(r.friendsHit)
        .arg(r.score).arg(r.coins).arg(r.xp));
    m_pages->setCurrentIndex(kResult);
}

void BugHuntOverlay::collect() {
    if (m_game.finished() && !m_collected) {
        m_collected = true;
        emit rewardCollected(m_game.result());              // MainWindow cong thuong truoc khi dong
    }
    emit closeRequested();
}

void BugHuntOverlay::keyPressEvent(QKeyEvent* e) {
    if (e->key() != Qt::Key_Escape) { QWidget::keyPressEvent(e); return; }
    switch (m_pages->currentIndex()) {
        case kIntro:  emit closeRequested(); break;
        case kPlay:   m_game.finishEarly(); showResult(); break;   // bo cuoc giua chung -> sang man ket qua
        case kResult: collect(); break;
    }
}

void BugHuntOverlay::showEvent(QShowEvent* e) {
    QWidget::showEvent(e);
    m_elapsed.restart();
    m_timer.start();
}

void BugHuntOverlay::hideEvent(QHideEvent* e) {
    QWidget::hideEvent(e);
    m_timer.stop();
}

void BugHuntOverlay::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), QColor(0, 0, 0, 105));               // lam toi man hinh phia sau
}

} // namespace ui
