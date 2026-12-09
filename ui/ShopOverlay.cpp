#include "ShopOverlay.h"
#include "PixelTheme.h"
#include "PixelWidgets.h"
#include "core/PlantFactory.h"
#include "core/Player.h"
#include "core/Shop.h"
#include <QButtonGroup>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>
#include <functional>
#include "SoundManager.h"

namespace ui {
using namespace theme;

namespace {

constexpr int kTabCount = 4;
const pg::ItemType kTabTypes[kTabCount] = {
    pg::ItemType::Seed, pg::ItemType::Fertilizer, pg::ItemType::PotSkin, pg::ItemType::Background};
const char* const kTabTitles[kTabCount] = {"Seeds", "Fertilizer", "Pot skins", "Backgrounds"};

QLabel* makeLabel(const QString& text, int px, const QColor& color, bool bold = true,
                  Qt::Alignment al = Qt::AlignLeft | Qt::AlignVCenter) {
    auto* l = new QLabel(text);
    l->setFont(theme::font(px, bold));
    l->setAlignment(al);
    l->setStyleSheet(QStringLiteral("color:%1;background:transparent;").arg(color.name()));
    return l;
}

QString fmtMinutes(double minutes) {
    const int t = static_cast<int>(minutes + 0.5);
    if (t < 60) return QStringLiteral("%1 min").arg(t);
    const int h = t / 60, m = t % 60;
    return m == 0 ? QStringLiteral("%1h").arg(h) : QStringLiteral("%1h %2m").arg(h).arg(m);
}

// Mot dong san pham: khung pixel ve o day, noi dung la widget con
class ItemRow : public QWidget {
public:
    explicit ItemRow(QWidget* parent = nullptr) : QWidget(parent) { setFixedHeight(92); }
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        drawPanel(p, rect().adjusted(0, 0, 0, -2), kPanelFill);
    }
};

// ---- Hinh minh hoa 64x64 ----

QColor swatchColor(const QString& id) {
    if (id.contains(QStringLiteral("blue")))   return QColor(0x4D, 0xA3, 0xE8);
    if (id.contains(QStringLiteral("gold")))   return QColor(0xF2, 0xB8, 0x2E);
    if (id.contains(QStringLiteral("clay")))   return QColor(0xC9, 0x7B, 0x4A);
    if (id.contains(QStringLiteral("forest"))) return QColor(0x4F, 0x9D, 0x69);
    if (id.contains(QStringLiteral("sunset"))) return QColor(0xF0, 0x8A, 0x5D);
    if (id.contains(QStringLiteral("night")))  return QColor(0x2B, 0x3A, 0x67);
    return QColor::fromHsv(static_cast<int>(qHash(id) % 360), 120, 200);
}

// Chua co anh that (assets/pots, assets/backgrounds): ve hinh tam theo mau cua id
QPixmap placeholder(const QString& id, bool pot) {
    QPixmap pm(64, 64);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    const QColor c = swatchColor(id);
    p.setPen(Qt::NoPen);
    if (pot) {
        p.fillRect(QRect(10, 20, 44, 10), c.lighter(125));   // vien chau
        p.fillRect(QRect(14, 30, 36, 26), c);
        p.fillRect(QRect(14, 50, 36, 6), c.darker(125));
    } else {
        p.fillRect(QRect(4, 8, 56, 48), c);
        p.fillRect(QRect(4, 40, 56, 16), c.darker(130));      // mat dat
        p.fillRect(QRect(42, 14, 9, 9), c.lighter(170));      // mat troi / trang
    }
    p.end();
    return pm;
}

QPixmap fadedCopy(const QPixmap& src) {      // lam mo hinh khi mon do chua mo khoa
    QPixmap out(src.size());
    out.fill(Qt::transparent);
    QPainter p(&out);
    p.setOpacity(0.4);
    p.drawPixmap(0, 0, src);
    return out;
}

QPixmap previewFor(const pg::Item& item, bool locked) {
    QPixmap pm(64, 64);
    pm.fill(Qt::transparent);
    QPainter p(&pm);

    switch (item.type()) {
    case pg::ItemType::Seed: {
        const auto& seed = static_cast<const pg::Seed&>(item);
        if (const pg::SpeciesInfo* sp = pg::PlantFactory::find(seed.speciesId())) {
            const QPixmap spr(QString::fromStdString(pg::framePath(*sp, sp->frameCount - 1)));
            if (!spr.isNull())    // sprite 32px: phong to 2 lan, giu pixel sac
                p.drawPixmap(0, 0, spr.scaled(64, 64, Qt::KeepAspectRatio, Qt::FastTransformation));
        }
        break;
    }
    case pg::ItemType::Fertilizer: {
        const QPixmap ic = theme::icon(QStringLiteral("sack"), 5);
        p.drawPixmap((64 - ic.width()) / 2, (64 - ic.height()) / 2, ic);
        break;
    }
    default: {   // do trang tri: anh that neu co, khong thi hinh tam
        const auto& c = static_cast<const pg::Cosmetic&>(item);
        QPixmap art(QStringLiteral(":/") + QString::fromStdString(c.assetPath()));
        if (art.isNull())
            art = placeholder(QString::fromStdString(c.id()), item.type() == pg::ItemType::PotSkin);
        else
            art = art.scaled(64, 64, Qt::KeepAspectRatio, Qt::FastTransformation);
        p.drawPixmap((64 - art.width()) / 2, (64 - art.height()) / 2, art);
        break;
    }
    }
    p.end();
    return locked ? fadedCopy(pm) : pm;
}

} // namespace

// ============================ Khung chinh ============================

ShopOverlay::ShopOverlay(pg::Player& player, const pg::Shop& shop, QWidget* parent)
    : QWidget(parent), m_player(player), m_shop(shop) {
    setFocusPolicy(Qt::StrongFocus);
    buildUi();
}

void ShopOverlay::buildUi() {
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);

    auto* panel = new PixelPanel;
    panel->setHeader(QStringLiteral("Shop"), kHeaderGreen, QStringLiteral("shop"));
    panel->setFill(kPanelPale);
    panel->setFixedSize(720, 520);
    outer->addWidget(panel, 0, Qt::AlignCenter);

    QVBoxLayout* v = panel->body();
    v->setSpacing(8);

    // --- Hang tab ---
    auto* tabs = new QHBoxLayout;
    tabs->setSpacing(6);
    m_tabGroup = new QButtonGroup(this);
    m_tabGroup->setExclusive(true);
    for (int i = 0; i < kTabCount; ++i) {
        auto* b = new PixelButton(QString::fromLatin1(kTabTitles[i]), PixelButton::Style::Secondary);
        b->setCheckable(true);
        b->setFixedSize(150, 38);
        if (i == 0) b->setChecked(true);
        m_tabGroup->addButton(b, i);
        tabs->addWidget(b);
    }
    tabs->addStretch(1);
    v->addLayout(tabs);
    connect(m_tabGroup, &QButtonGroup::idClicked, this, &ShopOverlay::setTab);

    // --- Hang coins + so luong ---
    auto* info = new QHBoxLayout;
    m_coins = makeLabel(QString(), 15, QColor(0x9A, 0x6B, 0x00));
    info->addWidget(m_coins);
    info->addStretch(1);

    m_qtyBox = new QWidget;
    auto* q = new QHBoxLayout(m_qtyBox);
    q->setContentsMargins(0, 0, 0, 0);
    q->setSpacing(6);
    q->addWidget(makeLabel(QStringLiteral("Amount"), 13, kText));
    m_qtyGroup = new QButtonGroup(this);
    m_qtyGroup->setExclusive(true);
    for (int n : {1, 5, 10}) {
        auto* b = new PixelButton(QStringLiteral("x%1").arg(n), PixelButton::Style::Secondary);
        b->setCheckable(true);
        b->setFixedSize(56, 32);
        if (n == 1) b->setChecked(true);
        m_qtyGroup->addButton(b, n);      // id = so luong
        q->addWidget(b);
    }
    connect(m_qtyGroup, &QButtonGroup::idClicked, this, [this](int n) { m_qty = n; rebuild(); });
    info->addWidget(m_qtyBox);
    v->addLayout(info);

    // --- Danh sach (cuon) ---
    m_scroll = new QScrollArea;
    m_scroll->setWidgetResizable(true);
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scroll->setStyleSheet(QStringLiteral(
        "QScrollArea{background:transparent;border:none;}"
        "QScrollArea > QWidget > QWidget{background:transparent;}"
        "QScrollBar:vertical{background:#DFF7EC;width:12px;border:2px solid #1F6F55;margin:0;}"
        "QScrollBar::handle:vertical{background:#1F9A73;min-height:24px;}"
        "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0;}"
        "QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical{background:transparent;}"));
    v->addWidget(m_scroll, 1);

    // --- Chan: thong bao + nut dong ---
    auto* bottom = new QHBoxLayout;
    m_footer = makeLabel(QString(), 13, kText);
    m_footer->setMinimumHeight(24);
    bottom->addWidget(m_footer, 1);
    auto* close = new PixelButton(QStringLiteral("Close"), PixelButton::Style::Primary);
    close->setFixedSize(110, 38);
    connect(close, &QAbstractButton::clicked, this, &ShopOverlay::closeRequested);
    bottom->addWidget(close);
    v->addLayout(bottom);
}

void ShopOverlay::open(int selectedSlot) {
    m_slot = selectedSlot;
    m_tab = 0;
    m_qty = 1;
    m_tabGroup->button(0)->setChecked(true);
    m_qtyGroup->button(1)->setChecked(true);
    setFooter(QString(), true);
    rebuild(false);
}

void ShopOverlay::setTab(int tab) {
    m_tab = std::clamp(tab, 0, kTabCount - 1);
    setFooter(QString(), true);
    rebuild(false);
}

void ShopOverlay::setFooter(const QString& text, bool good) {
    m_footer->setText(text);
    m_footer->setStyleSheet(QStringLiteral("color:%1;background:transparent;")
                                .arg(good ? kText.name() : QStringLiteral("#C0394F")));
}

void ShopOverlay::rebuild(bool keepScroll) {
    const int scrollPos = keepScroll ? m_scroll->verticalScrollBar()->value() : 0;
    m_coins->setText(QStringLiteral("Coins: %1").arg(m_player.coins()));
    m_qtyBox->setVisible(m_tab <= 1);                 // chi hat va phan bon mua nhieu cai

    auto* list = new QWidget;
    auto* v = new QVBoxLayout(list);
    v->setContentsMargins(2, 2, 8, 2);
    v->setSpacing(8);
    const auto items = m_shop.list(kTabTypes[m_tab]);
    for (const pg::Item* it : items) v->addWidget(makeRow(*it));
    if (items.empty()) v->addWidget(makeLabel(QStringLiteral("Nothing here yet."), 14, kText));
    v->addStretch(1);

    // rebuild co the duoc goi tu nut cua chinh danh sach cu: xoa tri hoan cho an toan
    if (QWidget* old = m_scroll->takeWidget()) { old->hide(); old->deleteLater(); }
    m_scroll->setWidget(list);
    QTimer::singleShot(0, this, [this, scrollPos] { m_scroll->verticalScrollBar()->setValue(scrollPos); });
}

// ============================ Mot dong san pham ============================

QWidget* ShopOverlay::makeRow(const pg::Item& item) {
    const bool consumable = item.type() == pg::ItemType::Seed || item.type() == pg::ItemType::Fertilizer;
    const bool locked = m_player.progress().level < item.unlockLevel();
    const int  owned  = m_player.inventory().count(item.id());
    const int  qty    = consumable ? m_qty : 1;
    const int  total  = item.price() * qty;
    const bool canAfford = m_player.coins() >= total;

    auto* row = new ItemRow;
    auto* h = new QHBoxLayout(row);
    h->setContentsMargins(12, 8, 12, 12);
    h->setSpacing(12);

    // --- hinh ---
    auto* pic = new QLabel;
    pic->setFixedSize(64, 64);
    pic->setAlignment(Qt::AlignCenter);
    pic->setPixmap(previewFor(item, locked));
    pic->setStyleSheet(QStringLiteral("background:transparent;"));
    h->addWidget(pic);

    // --- chu: toi da 3 dong ---
    QString lines;                       // HTML don gian, moi dong cach nhau <br>
    auto add = [&lines](const QString& s) {
        if (!lines.isEmpty()) lines += QStringLiteral("<br>");
        lines += s;
    };

    switch (item.type()) {
    case pg::ItemType::Seed: {
        const auto& seed = static_cast<const pg::Seed&>(item);
        if (const pg::SpeciesInfo* sp = pg::PlantFactory::find(seed.speciesId())) {
            if (sp->kind == pg::PlantKind::FruitTree) {
                add(QStringLiteral("<b style='color:#1F9A73'>MANY HARVESTS</b>  Grows in %1")
                        .arg(fmtMinutes(sp->growMinutes)));
                add(QStringLiteral("%1 coins each, fruit regrows in %2")
                        .arg(sp->basePrice).arg(fmtMinutes(sp->regrowMinutes)));
            } else {
                add(QStringLiteral("<b style='color:#C77F00'>ONE HARVEST</b>  Grows in %1")
                        .arg(fmtMinutes(sp->growMinutes)));
                add(QStringLiteral("Sells for %1 coins").arg(sp->basePrice));
            }
        }
        break;
    }
    case pg::ItemType::Fertilizer:
        add(QStringLiteral("+25% nutrient, grows 5 min faster"));
        add(QStringLiteral("Careful: 4 uses within 10 min kills the plant"));
        break;
    case pg::ItemType::PotSkin:
        add(QStringLiteral("Changes the pot of the selected slot"));
        break;
    case pg::ItemType::Background:
        add(QStringLiteral("Changes the room background"));
        break;
    default: break;
    }
    if (locked)          add(QStringLiteral("<b style='color:#C0394F'>Unlocks at level %1</b>").arg(item.unlockLevel()));
    else if (consumable) add(QStringLiteral("You have: %1").arg(owned));

    auto* texts = new QVBoxLayout;
    texts->setSpacing(2);
    texts->addWidget(makeLabel(QString::fromStdString(item.name()), 16, kText));
    auto* detail = makeLabel(lines, 12, kText, false, Qt::AlignLeft | Qt::AlignTop);
    detail->setTextFormat(Qt::RichText);
    detail->setWordWrap(true);
    texts->addWidget(detail, 1);
    h->addLayout(texts, 1);

    // --- gia + nut ---
    auto* right = new QVBoxLayout;
    right->setSpacing(4);

    const std::string id = item.id();
    QString btnText;
    bool    btnEnabled = false;
    QString priceText = QStringLiteral("%1 coins").arg(total);
    QString priceColor = (canAfford || locked) ? QStringLiteral("#9A6B00") : QStringLiteral("#C0394F");
    std::function<void()> onClick;

    if (consumable) {
        btnText = locked ? QStringLiteral("Locked")
                         : (qty > 1 ? QStringLiteral("Buy x%1").arg(qty) : QStringLiteral("Buy"));
        btnEnabled = !locked && canAfford;
        if (qty > 1) priceText += QStringLiteral(" (%1 each)").arg(item.price());
        onClick = [this, id] { buy(id); };
    } else if (owned > 0) {                                       // do trang tri da so huu
        priceText = QStringLiteral("Owned");
        priceColor = QStringLiteral("#1F9A73");
        const bool isPot = item.type() == pg::ItemType::PotSkin;
        const int unlocked = m_player.garden().unlockedCount();
        const int slot = std::clamp(m_slot, 0, std::max(0, unlocked - 1));
        const bool equipped = isPot ? m_player.garden().slot(slot).potSkinId() == id
                                    : m_player.backgroundId() == id;
        btnText = equipped ? QStringLiteral("Equipped") : QStringLiteral("Equip");
        btnEnabled = !equipped;
        onClick = [this, id, isPot] {
            if (isPot) emit equipPotRequested(QString::fromStdString(id));
            else       emit equipBackgroundRequested(QString::fromStdString(id));
            setFooter(QStringLiteral("Equipped!"), true);
            rebuild();
        };
    } else {
        btnText = locked ? QStringLiteral("Locked") : QStringLiteral("Buy");
        btnEnabled = !locked && canAfford;
        onClick = [this, id] { buy(id); };
    }

    right->addWidget(makeLabel(priceText, 13, QColor(priceColor), true, Qt::AlignRight | Qt::AlignVCenter));
    auto* btn = new PixelButton(btnText, PixelButton::Style::Primary);
    btn->setFixedSize(118, 38);
    btn->setEnabled(btnEnabled);
    connect(btn, &QAbstractButton::clicked, this, onClick);
    right->addWidget(btn, 0, Qt::AlignRight);
    h->addLayout(right);
    return row;
}

void ShopOverlay::buy(const std::string& itemId) {
    const pg::Item* item = m_shop.find(itemId);
    if (!item) return;
    const bool consumable = item->type() == pg::ItemType::Seed || item->type() == pg::ItemType::Fertilizer;
    const int qty = consumable ? m_qty : 1;
    const QString name = QString::fromStdString(item->name());

    switch (m_shop.buy(m_player, itemId, qty)) {
    case pg::BuyResult::Ok:
        ui::SoundManager::instance().play(ui::Sfx::Coin);
        setFooter(consumable ? QStringLiteral("Bought %1 x %2.").arg(qty).arg(name)
                             : QStringLiteral("Bought %1!").arg(name), true);
        emit purchased();
        break;
    case pg::BuyResult::NotEnoughCoins:
        setFooter(QStringLiteral("Not enough coins."), false);
        break;
    case pg::BuyResult::LevelTooLow:
        setFooter(QStringLiteral("Reach level %1 to unlock this.").arg(item->unlockLevel()), false);
        break;
    case pg::BuyResult::AlreadyOwned:
        setFooter(QStringLiteral("You already own this."), false);
        break;
    case pg::BuyResult::NotFound:
        setFooter(QStringLiteral("Item not found."), false);
        break;
    }
    rebuild();
}

// ============================ Su kien ============================

void ShopOverlay::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), QColor(0, 0, 0, 105));         // lam toi man hinh phia sau
}

void ShopOverlay::mousePressEvent(QMouseEvent* e) { e->accept(); }   // chan click xuong man hinh duoi

void ShopOverlay::keyPressEvent(QKeyEvent* e) {
    if (e->key() == Qt::Key_Escape) emit closeRequested();
    else QWidget::keyPressEvent(e);
}

} // namespace ui
