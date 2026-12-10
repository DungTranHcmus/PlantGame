#include "IndexOverlay.h"
#include <QAbstractButton>
#include <QFontMetrics>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollArea>
#include <QStackedWidget>
#include <QStringList>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>
#include "PixelTheme.h"
#include "PixelWidgets.h"
#include "core/Species.h"

namespace ui {
using namespace theme;

namespace {

constexpr int kColumns   = 5;     // so cot cua luoi
constexpr int kCardW     = 104;
constexpr int kCardH     = 124;
constexpr int kSpritePx  = 64;    // sprite 32x32 phong 2 lan trong the
constexpr int kPreviewPx = 128;   // sprite 32x32 phong 4 lan o trang chi tiet

QLabel* makeLabel(const QString& text, int px, const QColor& color, bool bold = true,
                  Qt::Alignment al = Qt::AlignLeft | Qt::AlignVCenter) {
    auto* l = new QLabel(text);
    l->setFont(theme::font(px, bold));
    l->setAlignment(al);
    l->setStyleSheet(QStringLiteral("color:%1;background:transparent;").arg(color.name()));
    return l;
}

QPixmap loadFrame(const pg::SpeciesInfo& s, int frame0) {
    return QPixmap(QString::fromStdString(pg::framePath(s, frame0)));
}

// Phong to giu net pixel-art (khong lam muot)
QPixmap scaledPixel(const QPixmap& src, int px) {
    if (src.isNull()) return src;
    return src.scaled(px, px, Qt::KeepAspectRatio, Qt::FastTransformation);
}

// Bong den cua sprite (giu nguyen hinh dang, doi het mau)
QPixmap silhouette(const QPixmap& src, const QColor& color) {
    if (src.isNull()) return src;
    QPixmap out(src.size());
    out.fill(Qt::transparent);
    QPainter p(&out);
    p.drawPixmap(0, 0, src);
    p.setCompositionMode(QPainter::CompositionMode_SourceIn);
    p.fillRect(out.rect(), color);
    return out;
}

QString kindText(pg::PlantKind k) {
    switch (k) {
        case pg::PlantKind::Crop:       return QStringLiteral("Single harvest");
        case pg::PlantKind::FruitTree:  return QStringLiteral("Bears fruit again and again");
        case pg::PlantKind::Ornamental: return QStringLiteral("Ornamental");
    }
    return {};
}

QString durationText(double minutes) {
    const int m = static_cast<int>(minutes + 0.5);
    if (m < 60) return QStringLiteral("%1 min").arg(m);
    const int h = m / 60, r = m % 60;
    return r ? QStringLiteral("%1 h %2 min").arg(h).arg(r) : QStringLiteral("%1 h").arg(h);
}

QString timesText(int n) { return n == 1 ? QStringLiteral("1 time") : QStringLiteral("%1 times").arg(n); }

} // namespace

// ----------------------------------------------------------------------------
// Mot o trong luoi: sprite (hoac bong den) + ten + so lan thu hoach
// ----------------------------------------------------------------------------
class IndexCard : public QAbstractButton {
public:
    explicit IndexCard(const pg::SpeciesInfo& info, QWidget* parent = nullptr)
        : QAbstractButton(parent), m_name(QString::fromStdString(info.displayName)) {
        setFixedSize(kCardW, kCardH);
        setAttribute(Qt::WA_Hover);
        setFocusPolicy(Qt::NoFocus);
        // Khung cuoi = cay truong thanh (cay an trai thi la khung co trai)
        m_sprite = scaledPixel(loadFrame(info, std::max(0, info.frameCount - 1)), kSpritePx);
        m_shadow = silhouette(m_sprite, QColor(0x8F, 0xB3, 0xA5));
        setState(pg::DiscoverState::Unknown, 0);
    }

    void setState(pg::DiscoverState s, int harvested) {
        m_state = s;
        m_harvested = harvested;
        setCursor(s == pg::DiscoverState::Unknown ? Qt::ArrowCursor : Qt::PointingHandCursor);
        update();
    }
    pg::DiscoverState state() const { return m_state; }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        QColor fill = (m_state == pg::DiscoverState::Harvested) ? kPanelFill : kPanelPale;
        if (m_state != pg::DiscoverState::Unknown && underMouse()) fill = fill.lighter(106);
        const QRect inner = drawPanel(p, rect(), fill);

        const QPixmap& pm = (m_state == pg::DiscoverState::Unknown) ? m_shadow : m_sprite;
        if (!pm.isNull()) {
            if (m_state == pg::DiscoverState::Planted) p.setOpacity(0.55);   // da trong nhung chua thu hoach: hoi mo
            p.drawPixmap(inner.center().x() - pm.width() / 2, inner.top() + 8 + (kSpritePx - pm.height()) / 2, pm);
            p.setOpacity(1.0);
        }

        const QString name = (m_state == pg::DiscoverState::Unknown) ? QStringLiteral("???") : m_name;
        p.setFont(theme::font(12, true));
        p.setPen(kText);
        const QFontMetrics fm(p.font());
        const QRect nameRect(inner.left() + 3, inner.top() + 8 + kSpritePx + 2, inner.width() - 6, 18);
        p.drawText(nameRect, Qt::AlignCenter, fm.elidedText(name, Qt::ElideRight, nameRect.width()));

        QString sub;
        switch (m_state) {
            case pg::DiscoverState::Unknown:   sub = QStringLiteral("Not found"); break;
            case pg::DiscoverState::Planted:   sub = QStringLiteral("Planted"); break;
            case pg::DiscoverState::Harvested: sub = QStringLiteral("Harvested x%1").arg(m_harvested); break;
        }
        p.setFont(theme::font(11, false));
        const QFontMetrics fm2(p.font());
        const QRect subRect(inner.left() + 3, nameRect.bottom() + 1, inner.width() - 6, 16);
        p.drawText(subRect, Qt::AlignCenter, fm2.elidedText(sub, Qt::ElideRight, subRect.width()));
    }

private:
    QString           m_name;
    QPixmap           m_sprite, m_shadow;
    pg::DiscoverState m_state = pg::DiscoverState::Unknown;
    int               m_harvested = 0;
};

// ----------------------------------------------------------------------------
// Thanh tien do suu tam "6/23"
// ----------------------------------------------------------------------------
class IndexProgress : public QWidget {
public:
    IndexProgress() { setFixedHeight(20); }

    void set(int done, int total) {
        m_done = done;
        m_total = std::max(1, total);
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        constexpr int kTextW = 64;
        const QRect bar(0, 1, width() - kTextW, height() - 2);
        const double fraction = std::clamp(static_cast<double>(m_done) / m_total, 0.0, 1.0);
        drawSegmentBar(p, bar, fraction, m_done >= m_total ? kHeaderGreen : kBarWater, std::clamp(m_total, 1, 25));
        p.setFont(theme::font(13, true));
        p.setPen(kText);
        p.drawText(QRect(width() - kTextW + 10, 0, kTextW - 10, height()), Qt::AlignVCenter | Qt::AlignLeft,
                   QStringLiteral("%1/%2").arg(m_done).arg(m_total));
    }

private:
    int m_done = 0, m_total = 1;
};

IndexOverlay::IndexOverlay(QWidget* parent) : QWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);

    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);

    m_panel = new PixelPanel;
    m_panel->setHeader(QStringLiteral("Index"), kHeaderGreen, QStringLiteral("sprout"));
    m_panel->setFill(kPanelPale);
    m_panel->setFixedSize(660, 540);
    outer->addWidget(m_panel, 0, Qt::AlignCenter);

    QVBoxLayout* v = m_panel->body();
    v->setSpacing(10);

    m_pages = new QStackedWidget;
    v->addWidget(m_pages, 1);

    // ---------------- Trang 0: luoi cac loai cay ----------------
    auto* gridPage = new QWidget;
    auto* gv = new QVBoxLayout(gridPage);
    gv->setContentsMargins(0, 0, 0, 0);
    gv->setSpacing(8);

    m_summary = makeLabel(QString(), 13, kText, true);
    gv->addWidget(m_summary);
    m_progress = new IndexProgress;
    gv->addWidget(m_progress);

    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setStyleSheet(QStringLiteral(
        "QScrollArea{background:transparent;border:none;}"
        "QScrollArea > QWidget > QWidget{background:transparent;}"
        "QScrollBar:vertical{background:#DFF7EC;width:12px;border:2px solid #1F6F55;margin:0;}"
        "QScrollBar::handle:vertical{background:#1F9A73;min-height:24px;}"
        "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0;}"
        "QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical{background:transparent;}"));
    auto* holder = new QWidget;
    auto* grid = new QGridLayout(holder);
    grid->setContentsMargins(6, 6, 6, 6);
    grid->setSpacing(10);
    const std::vector<pg::SpeciesInfo>& catalog = pg::speciesCatalog();
    for (std::size_t i = 0; i < catalog.size(); ++i) {
        auto* card = new IndexCard(catalog[i]);
        m_cards.push_back(card);
        grid->addWidget(card, static_cast<int>(i) / kColumns, static_cast<int>(i) % kColumns);
        connect(card, &QAbstractButton::clicked, this, [this, i] {
            if (m_cards[i]->state() != pg::DiscoverState::Unknown) showDetail(static_cast<int>(i));
        });
    }
    grid->setRowStretch(static_cast<int>(catalog.size()) / kColumns + 1, 1);    // day cac o len tren
    scroll->setWidget(holder);
    gv->addWidget(scroll, 1);
    m_pages->addWidget(gridPage);

    // ---------------- Trang 1: chi tiet mot loai ----------------
    auto* detailPage = new QWidget;
    auto* dv = new QVBoxLayout(detailPage);
    dv->setContentsMargins(4, 4, 4, 4);
    dv->setSpacing(10);

    m_detailName = makeLabel(QString(), 22, kText, true, Qt::AlignCenter);
    dv->addWidget(m_detailName);

    auto* mid = new QHBoxLayout;
    mid->setSpacing(18);
    auto* previewCol = new QVBoxLayout;
    m_preview = new QLabel;
    m_preview->setFixedSize(kPreviewPx + 24, kPreviewPx + 24);
    m_preview->setAlignment(Qt::AlignCenter);
    m_preview->setStyleSheet(QStringLiteral("background:%1;border:2px solid %2;")
                                 .arg(kTrough.name(), kOutline.name()));
    m_stage = makeLabel(QString(), 12, kText, false, Qt::AlignCenter);
    previewCol->addWidget(m_preview, 0, Qt::AlignHCenter);
    previewCol->addWidget(m_stage);
    previewCol->addStretch(1);
    mid->addLayout(previewCol);

    m_detailInfo = makeLabel(QString(), 15, kText, false, Qt::AlignLeft | Qt::AlignTop);
    m_detailInfo->setWordWrap(true);
    mid->addWidget(m_detailInfo, 1);
    dv->addLayout(mid, 1);
    m_pages->addWidget(detailPage);

    // ---------------- Chan: Back (chi hien o trang chi tiet) + Close ----------------
    auto* bottom = new QHBoxLayout;
    m_back = new PixelButton(QStringLiteral("Back"), PixelButton::Style::Secondary);
    m_back->setFixedSize(110, 38);
    m_back->hide();
    connect(m_back, &QAbstractButton::clicked, this, &IndexOverlay::showGrid);
    bottom->addWidget(m_back);
    bottom->addStretch(1);
    auto* close = new PixelButton(QStringLiteral("Close"), PixelButton::Style::Primary);
    close->setFixedSize(110, 38);
    connect(close, &QAbstractButton::clicked, this, &IndexOverlay::closeRequested);
    bottom->addWidget(close);
    v->addLayout(bottom);

    m_timer = new QTimer(this);
    m_timer->setInterval(350);
    connect(m_timer, &QTimer::timeout, this, &IndexOverlay::advancePreview);

    setCollection(m_data);
}

void IndexOverlay::open() { showGrid(); }

void IndexOverlay::setCollection(const pg::Collection& data) {
    m_data = data;
    const std::vector<pg::SpeciesInfo>& catalog = pg::speciesCatalog();
    for (std::size_t i = 0; i < m_cards.size() && i < catalog.size(); ++i)
        m_cards[i]->setState(m_data.stateOf(catalog[i].id), m_data.harvested(catalog[i].id));
    m_summary->setText(QStringLiteral("Collected %1 of %2 plants  (harvest each kind once)")
                           .arg(m_data.completedCount()).arg(pg::Collection::totalSpecies()));
    m_progress->set(m_data.completedCount(), pg::Collection::totalSpecies());
    if (m_detailIndex >= 0) refreshDetail();
}

void IndexOverlay::showGrid() {
    m_timer->stop();
    m_detailIndex = -1;
    m_pages->setCurrentIndex(0);
    m_back->hide();
}

void IndexOverlay::showDetail(int index) {
    const std::vector<pg::SpeciesInfo>& catalog = pg::speciesCatalog();
    if (index < 0 || index >= static_cast<int>(catalog.size())) return;
    m_detailIndex = index;
    m_previewFrame = 0;
    m_pages->setCurrentIndex(1);
    m_back->show();
    refreshDetail();
    m_preview->setPixmap(scaledPixel(loadFrame(catalog[static_cast<std::size_t>(index)], 0), kPreviewPx));
    m_stage->setText(QStringLiteral("Growth 1/%1").arg(std::max(1, catalog[static_cast<std::size_t>(index)].frameCount)));
    m_timer->start();
}

void IndexOverlay::refreshDetail() {
    const std::vector<pg::SpeciesInfo>& catalog = pg::speciesCatalog();
    if (m_detailIndex < 0 || m_detailIndex >= static_cast<int>(catalog.size())) return;
    const pg::SpeciesInfo& s = catalog[static_cast<std::size_t>(m_detailIndex)];

    m_detailName->setText(QString::fromStdString(s.displayName));

    QStringList lines;
    lines << QStringLiteral("Type: %1").arg(kindText(s.kind));
    lines << QStringLiteral("Seed price: %1 coins").arg(s.seedPrice);
    if (s.kind == pg::PlantKind::FruitTree)
        lines << QStringLiteral("Each harvest: %1 coins").arg(s.basePrice);
    else if (s.kind == pg::PlantKind::Crop)
        lines << QStringLiteral("Sells for: %1 coins").arg(s.basePrice);
    lines << QStringLiteral("Grow time: %1").arg(durationText(s.growMinutes));
    lines << QStringLiteral("Harvest XP: %1").arg(s.harvestXp);
    lines << QString();
    lines << QStringLiteral("Planted: %1").arg(timesText(m_data.planted(s.id)));
    lines << QStringLiteral("Harvested: %1").arg(timesText(m_data.harvested(s.id)));
    m_detailInfo->setText(lines.join(QLatin1Char('\n')));
}

void IndexOverlay::advancePreview() {
    const std::vector<pg::SpeciesInfo>& catalog = pg::speciesCatalog();
    if (m_detailIndex < 0 || m_detailIndex >= static_cast<int>(catalog.size())) return;
    const pg::SpeciesInfo& s = catalog[static_cast<std::size_t>(m_detailIndex)];
    const int frames = std::max(1, s.frameCount);
    m_previewFrame = (m_previewFrame + 1) % frames;
    m_preview->setPixmap(scaledPixel(loadFrame(s, m_previewFrame), kPreviewPx));
    m_stage->setText(QStringLiteral("Growth %1/%2").arg(m_previewFrame + 1).arg(frames));
}

void IndexOverlay::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), QColor(0, 0, 0, 105));
}

void IndexOverlay::mousePressEvent(QMouseEvent* e) {
    if (!m_panel->geometry().contains(e->pos())) emit closeRequested();   // bam ra ngoai khung: dong
    e->accept();
}

void IndexOverlay::keyPressEvent(QKeyEvent* e) {
    if (e->key() == Qt::Key_Escape) {
        if (m_detailIndex >= 0) showGrid();       // dang xem chi tiet: Esc quay lai luoi
        else emit closeRequested();
    } else {
        QWidget::keyPressEvent(e);
    }
}

void IndexOverlay::hideEvent(QHideEvent* e) {
    m_timer->stop();
    QWidget::hideEvent(e);
}

} // namespace ui
