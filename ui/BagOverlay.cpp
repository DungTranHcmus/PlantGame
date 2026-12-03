#include "BagOverlay.h"
#include "PixelTheme.h"
#include "PixelWidgets.h"
#include "PotSkins.h"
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
#include <vector>

namespace ui {
using namespace theme;

namespace {

constexpr int kTabCount = 4;
const pg::ItemType kTabTypes[kTabCount] = {
    pg::ItemType::Seed, pg::ItemType::Fertilizer, pg::ItemType::PotSkin, pg::ItemType::Background};
const char* const kTabTitles[kTabCount] = {"Seeds", "Fertilizer", "Pot skins", "Backgrounds"};

// Mot muc trong tui: do da mua, hoac do mac dinh (chau / nen luc dau, khong co trong Shop)
struct Entry {
    std::string  id;
    QString      name;
    pg::ItemType type;
    std::string  assetPath;          // chi cho do trang tri
    const pg::Item* item = nullptr;  // nullptr neu la do mac dinh
};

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

class ItemRow : public QWidget {
public:
    explicit ItemRow(QWidget* parent = nullptr) : QWidget(parent) { setFixedHeight(92); }
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        drawPanel(p, rect().adjusted(0, 0, 0, -2), kPanelFill);
    }
};

QColor swatchColor(const QString& id) {
    if (id.contains(QStringLiteral("blue")))    return QColor(0x4D, 0xA3, 0xE8);
    if (id.contains(QStringLiteral("gold")))    return QColor(0xF2, 0xB8, 0x2E);
    if (id.contains(QStringLiteral("clay")))    return QColor(0xC9, 0x7B, 0x4A);
    if (id.contains(QStringLiteral("forest")))  return QColor(0x4F, 0x9D, 0x69);
    if (id.contains(QStringLiteral("sunset")))  return QColor(0xF0, 0x8A, 0x5D);
    if (id.contains(QStringLiteral("night")))   return QColor(0x2B, 0x3A, 0x67);
    if (id.contains(QStringLiteral("default"))) return QColor(0xA8, 0x69, 0x3A);   // chau nau mac dinh
    return QColor::fromHsv(static_cast<int>(qHash(id) % 360), 120, 200);
}

QPixmap placeholder(const QString& id, bool pot) {
    QPixmap pm(64, 64);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    const QColor c = swatchColor(id);
    p.setPen(Qt::NoPen);
    if (pot) {
        p.fillRect(QRect(10, 20, 44, 10), c.lighter(125));
        p.fillRect(QRect(14, 30, 36, 26), c);
        p.fillRect(QRect(14, 50, 36, 6), c.darker(125));
    } else {
        p.fillRect(QRect(4, 8, 56, 48), c);
        p.fillRect(QRect(4, 40, 56, 16), c.darker(130));
        p.fillRect(QRect(42, 14, 9, 9), c.lighter(170));
    }
    p.end();
    return pm;
}

QPixmap previewFor(const Entry& e) {
    QPixmap pm(64, 64);
    pm.fill(Qt::transparent);
    QPainter p(&pm);

    switch (e.type) {
    case pg::ItemType::Seed: {
        const auto& seed = static_cast<const pg::Seed&>(*e.item);
        if (const pg::SpeciesInfo* sp = pg::PlantFactory::find(seed.speciesId())) {
            const QPixmap spr(QString::fromStdString(pg::framePath(*sp, sp->frameCount - 1)));
            if (!spr.isNull())
                p.drawPixmap(0, 0, spr.scaled(64, 64, Qt::KeepAspectRatio, Qt::FastTransformation));
        }
        break;
    }
    case pg::ItemType::Fertilizer: {
        const QPixmap ic = theme::icon(QStringLiteral("sack"), 5);
        p.drawPixmap((64 - ic.width()) / 2, (64 - ic.height()) / 2, ic);
        break;
    }
    default: {
        const QString id = QString::fromStdString(e.id);
        QPixmap art;
        if (id == QStringLiteral("bg_default"))                 // nen mac dinh = anh game dang dung
            art = QPixmap(QStringLiteral(":/assets/ui/background.png"));
        else if (!e.assetPath.empty())
            art = QPixmap(QStringLiteral(":/") + QString::fromStdString(e.assetPath));
        if (art.isNull()) art = placeholder(id, e.type == pg::ItemType::PotSkin);
        else              art = art.scaled(64, 64, Qt::KeepAspectRatio, Qt::FastTransformation);
        p.drawPixmap((64 - art.width()) / 2, (64 - art.height()) / 2, art);
        break;
    }
    }
    p.end();
    return pm;
}

} // namespace

// ============================ Khung chinh ============================

BagOverlay::BagOverlay(pg::Player& player, const pg::Shop& shop, QWidget* parent)
    : QWidget(parent), m_player(player), m_shop(shop) {
    setFocusPolicy(Qt::StrongFocus);
    buildUi();
}

void BagOverlay::buildUi() {
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);

    auto* panel = new PixelPanel;
    panel->setHeader(QStringLiteral("Bag"), kHeaderOrange, QStringLiteral("bag"));
    panel->setFill(kPanelPale);
    panel->setFixedSize(720, 520);
    outer->addWidget(panel, 0, Qt::AlignCenter);

    QVBoxLayout* v = panel->body();
    v->setSpacing(8);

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
    connect(m_tabGroup, &QButtonGroup::idClicked, this, &BagOverlay::setTab);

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

    auto* bottom = new QHBoxLayout;
    m_footer = makeLabel(QString(), 13, kText);
    m_footer->setMinimumHeight(24);
    bottom->addWidget(m_footer, 1);
    auto* close = new PixelButton(QStringLiteral("Close"), PixelButton::Style::Primary);
    close->setFixedSize(110, 38);
    connect(close, &QAbstractButton::clicked, this, &BagOverlay::closeRequested);
    bottom->addWidget(close);
    v->addLayout(bottom);
}

void BagOverlay::open(int selectedSlot) {
    m_slot = selectedSlot;
    m_tab = 0;
    m_tabGroup->button(0)->setChecked(true);
    setFooter(QString(), true);
    rebuild(false);
}

void BagOverlay::setTab(int tab) {
    m_tab = std::clamp(tab, 0, kTabCount - 1);
    setFooter(QString(), true);
    rebuild(false);
}

void BagOverlay::setFooter(const QString& text, bool good) {
    m_footer->setText(text);
    m_footer->setStyleSheet(QStringLiteral("color:%1;background:transparent;")
                                .arg(good ? kText.name() : QStringLiteral("#C0394F")));
}

void BagOverlay::rebuild(bool keepScroll) {
    const int scrollPos = keepScroll ? m_scroll->verticalScrollBar()->value() : 0;
    const pg::ItemType type = kTabTypes[m_tab];
    const bool cosmetic = type == pg::ItemType::PotSkin || type == pg::ItemType::Background;

    // --- gom do dang co ---
    std::vector<Entry> entries;
    if (type == pg::ItemType::PotSkin)
        entries.push_back({"pot_default", QStringLiteral("Basic pot"), type, kDefaultPotAsset, nullptr});
    if (type == pg::ItemType::Background)
        entries.push_back({"bg_default", QStringLiteral("Default background"), type, "", nullptr});
    for (const pg::Item* it : m_shop.list(type)) {
        if (m_player.inventory().count(it->id()) <= 0) continue;
        std::string asset;
        if (cosmetic) asset = static_cast<const pg::Cosmetic*>(it)->assetPath();
        entries.push_back({it->id(), QString::fromStdString(it->name()), type, asset, it});
    }

    // --- dung danh sach ---
    const int unlocked = m_player.garden().unlockedCount();
    const int slot = std::clamp(m_slot, 0, std::max(0, unlocked - 1));
    const pg::GardenSlot& gs = m_player.garden().slot(slot);

    auto* list = new QWidget;
    auto* v = new QVBoxLayout(list);
    v->setContentsMargins(2, 2, 8, 2);
    v->setSpacing(8);

    for (const Entry& e : entries) {
        const int owned = m_player.inventory().count(e.id);

        auto* row = new ItemRow;
        auto* h = new QHBoxLayout(row);
        h->setContentsMargins(12, 8, 12, 12);
        h->setSpacing(12);

        auto* pic = new QLabel;
        pic->setFixedSize(64, 64);
        pic->setAlignment(Qt::AlignCenter);
        pic->setPixmap(previewFor(e));
        pic->setStyleSheet(QStringLiteral("background:transparent;"));
        h->addWidget(pic);

        // --- chu ---
        QString lines;
        auto add = [&lines](const QString& s) {
            if (!lines.isEmpty()) lines += QStringLiteral("<br>");
            lines += s;
        };
        QString btnText;
        bool btnEnabled = false;
        std::function<void()> onClick;
        const std::string id = e.id;

        switch (e.type) {
        case pg::ItemType::Seed: {
            const auto& seed = static_cast<const pg::Seed&>(*e.item);
            const std::string speciesId = seed.speciesId();
            if (const pg::SpeciesInfo* sp = pg::PlantFactory::find(speciesId)) {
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
            add(QStringLiteral("In bag: %1").arg(owned));
            const bool slotFree = slot < unlocked && gs.empty();
            btnText = QStringLiteral("Plant");
            btnEnabled = slotFree;
            if (!slotFree) add(QStringLiteral("<b style='color:#C0394F'>Select an empty slot to plant</b>"));
            onClick = [this, speciesId, slot] {
                emit plantSeedRequested(QString::fromStdString(speciesId));
                const bool done = !m_player.garden().slot(slot).empty();
                setFooter(done ? QStringLiteral("Planted!") : QStringLiteral("Could not plant that seed."), done);
                rebuild();
            };
            break;
        }
        case pg::ItemType::Fertilizer: {
            add(QStringLiteral("+25% nutrient, grows 5 min faster"));
            add(QStringLiteral("Careful: 4 uses within 10 min kills the plant"));
            add(QStringLiteral("In bag: %1").arg(owned));
            const pg::Plant* pl = slot < unlocked ? gs.plant() : nullptr;
            const bool usable = pl && !pl->isWithered();
            btnText = QStringLiteral("Use");
            btnEnabled = usable;
            if (!usable) add(QStringLiteral("<b style='color:#C0394F'>Select a living plant first</b>"));
            onClick = [this, id] {
                const int before = m_player.inventory().count(id);
                emit useFertilizerRequested();
                const bool done = m_player.inventory().count(id) < before;   // nguoi choi co the bam "No"
                setFooter(done ? QStringLiteral("Fertilizer used.") : QStringLiteral("Not used."), done);
                rebuild();
            };
            break;
        }
        default: {
            const bool isPot = e.type == pg::ItemType::PotSkin;
            add(isPot ? QStringLiteral("Pot for slot %1").arg(slot + 1)
                      : QStringLiteral("Room background"));
            const bool equipped = isPot ? gs.potSkinId() == id : m_player.backgroundId() == id;
            btnText = equipped ? QStringLiteral("Equipped") : QStringLiteral("Equip");
            btnEnabled = !equipped;
            onClick = [this, id, isPot] {
                if (isPot) emit equipPotRequested(QString::fromStdString(id));
                else       emit equipBackgroundRequested(QString::fromStdString(id));
                setFooter(QStringLiteral("Equipped!"), true);
                rebuild();
            };
            break;
        }
        }

        auto* texts = new QVBoxLayout;
        texts->setSpacing(2);
        texts->addWidget(makeLabel(e.name, 16, kText));
        auto* detail = makeLabel(lines, 12, kText, false, Qt::AlignLeft | Qt::AlignTop);
        detail->setTextFormat(Qt::RichText);
        detail->setWordWrap(true);
        texts->addWidget(detail, 1);
        h->addLayout(texts, 1);

        auto* btn = new PixelButton(btnText, PixelButton::Style::Primary);
        btn->setFixedSize(118, 38);
        btn->setEnabled(btnEnabled);
        connect(btn, &QAbstractButton::clicked, this, onClick);
        h->addWidget(btn, 0, Qt::AlignVCenter);

        v->addWidget(row);
    }

    if (entries.empty()) {
        const QString what = type == pg::ItemType::Seed ? QStringLiteral("seeds") : QStringLiteral("fertilizer");
        auto* none = makeLabel(QStringLiteral("You have no %1. Visit the Shop!").arg(what), 14, kText);
        none->setAlignment(Qt::AlignCenter);
        v->addWidget(none);
    }
    v->addStretch(1);

    // rebuild duoc goi tu nut cua chinh danh sach cu: xoa tri hoan cho an toan
    if (QWidget* old = m_scroll->takeWidget()) { old->hide(); old->deleteLater(); }
    m_scroll->setWidget(list);
    QTimer::singleShot(0, this, [this, scrollPos] { m_scroll->verticalScrollBar()->setValue(scrollPos); });
}

// ============================ Su kien ============================

void BagOverlay::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), QColor(0, 0, 0, 105));
}

void BagOverlay::mousePressEvent(QMouseEvent* e) { e->accept(); }

void BagOverlay::keyPressEvent(QKeyEvent* e) {
    if (e->key() == Qt::Key_Escape) emit closeRequested();
    else QWidget::keyPressEvent(e);
}

} // namespace ui
