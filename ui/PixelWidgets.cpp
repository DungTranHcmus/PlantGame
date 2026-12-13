#include "PixelWidgets.h"
#include "PixelTheme.h"
#include <QEnterEvent>
#include <QPainter>
#include <QVBoxLayout>
#include "SoundManager.h"

namespace ui {
using namespace theme;

// ============================ PixelPanel ============================

PixelPanel::PixelPanel(QWidget* parent)
    : QWidget(parent), m_body(new QVBoxLayout(this)), m_headerColor(kHeaderGreen), m_fill(kPanelFill) {
    m_body->setSpacing(6);
    updateMargins();
}

void PixelPanel::setHeader(const QString& title, const QColor& color, const QString& iconName) {
    m_title = title;
    m_headerColor = color;
    m_icon = iconName;
    m_hasHeader = true;
    updateMargins();
    update();
}

void PixelPanel::setFill(const QColor& c) { m_fill = c; update(); }

void PixelPanel::updateMargins() {
    const int top = 3 + (m_hasHeader ? kHeaderHeight : 0) + 6;
    m_body->setContentsMargins(3 + 8, top, 3 + 8, 3 + kBottomShade + 6);
}

void PixelPanel::paintEvent(QPaintEvent*) {
    QPainter p(this);
    if (m_hasHeader) drawHeaderPanel(p, rect(), m_title, m_headerColor, m_icon, kHeaderHeight, m_fill);
    else             drawPanel(p, rect(), m_fill);
}

// ============================ StatBar ============================

StatBar::StatBar(const QString& label, const QString& iconName, const QColor& barColor,
                 bool framed, QWidget* parent)
    : QWidget(parent), m_label(label), m_icon(iconName), m_color(barColor), m_framed(framed) {
    setMinimumHeight(74);
}

void StatBar::setValue(double value, double maxValue) {
    m_value = value;
    m_max = maxValue > 0 ? maxValue : 1;
    update();
}

void StatBar::paintEvent(QPaintEvent*) {
    QPainter p(this);
    QRect in = rect();
    if (m_framed) in = drawPanel(p, rect());

    // icon ben trai
    const QPixmap ic = theme::icon(m_icon, 3);
    const int ix = in.left() + 10;
    p.drawPixmap(ix, in.top() + (in.height() - ic.height()) / 2, ic);

    const int tx = ix + ic.width() + 10;
    const int tr = in.right() - 12;

    p.setPen(kText);
    p.setFont(theme::font(13, true));
    p.drawText(QRect(tx, in.top() + 6, tr - tx, 18), Qt::AlignLeft | Qt::AlignVCenter, m_label);

    drawSegmentBar(p, QRect(tx, in.top() + 25, tr - tx, 16), m_value / m_max, m_color);

    p.setFont(theme::font(12, true));
    p.setPen(kText.lighter(130));
    p.drawText(QRect(tx, in.top() + 43, tr - tx, 16), Qt::AlignRight | Qt::AlignVCenter,
               QStringLiteral("%1 / %2").arg(qRound(m_value)).arg(qRound(m_max)));
}

// ============================ PixelButton ============================

PixelButton::PixelButton(Style style, QWidget* parent)
    : QAbstractButton(parent), m_style(style), m_headerColor(kHeaderGreen) { init(); }

PixelButton::PixelButton(const QString& text, Style style, QWidget* parent)
    : QAbstractButton(parent), m_style(style), m_headerColor(kHeaderGreen) { setText(text); init(); }

void PixelButton::init() {
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(m_style == Style::Primary || m_style == Style::Secondary ? Qt::TabFocus : Qt::NoFocus);
    connect(this, &QAbstractButton::clicked, this, [] {
        ui::SoundManager::instance().play(ui::Sfx::Click);
    });
}

void PixelButton::setIconName(const QString& name) { m_iconName = name; update(); }
void PixelButton::setPixmap(const QPixmap& pm)     { m_pixmap = pm; update(); }

QSize PixelButton::sizeHint() const {
    switch (m_style) {
        case Style::Primary:
        case Style::Secondary: return {240, 46};
        case Style::Card:      return {150, 150};
        case Style::Icon:      return {58, 58};
        case Style::Row:       return {240, 54};
    }
    return {100, 40};
}

void PixelButton::enterEvent(QEnterEvent* e) { m_hover = true;  update(); QAbstractButton::enterEvent(e); }
void PixelButton::leaveEvent(QEvent* e)      { m_hover = false; update(); QAbstractButton::leaveEvent(e); }

void PixelButton::paintEvent(QPaintEvent*) {
    QPainter p(this);
    if (!isEnabled()) p.setOpacity(0.5);

    const bool down = isDown() || (isCheckable() && isChecked());
    const QRect r = rect().adjusted(0, 0, 0, -2).translated(0, down ? 2 : 0);   // nhan xuong 2px
    const bool lit = m_hover && isEnabled();

    switch (m_style) {
    case Style::Primary:
    case Style::Secondary: {
        const bool primary = m_style == Style::Primary;
        QColor fill = primary ? kHeaderGreen : QColor(0xB5, 0xF0, 0xD6);
        if (lit) fill = fill.lighter(112);
        const QRect in = drawPanel(p, r, fill);
        p.setFont(theme::font(16, true));
        p.setPen(primary ? kTextLight : kText);
        p.drawText(in, Qt::AlignCenter, text());
        if (hasFocus()) {                                    // vien nhay cho ban phim
            p.setPen(QPen(primary ? kTextLight : kText, 1, Qt::DotLine));
            p.drawRect(in.adjusted(4, 4, -5, -5));
        }
        break;
    }
    case Style::Card: {
        const QRect body = drawHeaderPanel(p, r, text(), m_headerColor, m_iconName, 30,
                                           lit ? kPanelFill.lighter(108) : kPanelFill);
        QPixmap pm = m_pixmap.isNull() ? theme::icon(m_iconName, 6) : m_pixmap;
        if (!m_pixmap.isNull()) {                             // sprite 32px: phong to nguyen so lan
            const int k = qMax(1, body.height() / m_pixmap.height());
            pm = m_pixmap.scaled(m_pixmap.size() * k, Qt::KeepAspectRatio, Qt::FastTransformation);
        }
        p.drawPixmap(body.left() + (body.width() - pm.width()) / 2,
                     body.top() + (body.height() - pm.height()) / 2, pm);
        break;
    }
    case Style::Icon: {
        const QRect in = drawPanel(p, r, lit ? kPanelFill.lighter(110) : kPanelFill);
        QPixmap pm;
        if (!m_pixmap.isNull()) {                             // icon ảnh (vd. ui_camera.png 32px): phóng nguyên số lần, giữ nét pixel
            const int k = qMax(1, qRound(in.height() * 0.8 / m_pixmap.height()));
            pm = m_pixmap.scaled(m_pixmap.size() * k, Qt::KeepAspectRatio, Qt::FastTransformation);
        } else {
            pm = theme::icon(m_iconName, 3);                  // icon vẽ bằng code
        }
        p.drawPixmap(in.left() + (in.width() - pm.width()) / 2,
                     in.top() + (in.height() - pm.height()) / 2, pm);
        break;
    }
    case Style::Row: {
        p.setPen(Qt::NoPen);
        p.fillRect(r, lit ? QColor(0xEC, 0xFC, 0xF4) : QColor(0xC4, 0xF1, 0xDC));
        p.fillRect(QRect(r.left(), r.bottom() - 1, r.width(), 2), QColor(0x8F, 0xD8, 0xB9));
        int x = r.left() + 14;
        if (!m_iconName.isEmpty()) {
            const QPixmap pm = theme::icon(m_iconName, 3);
            p.drawPixmap(x, r.top() + (r.height() - pm.height()) / 2, pm);
            x += pm.width() + 12;
        }
        p.setFont(theme::font(16, true));
        p.setPen(kText);
        p.drawText(QRect(x, r.top(), r.right() - x - 8, r.height()), Qt::AlignVCenter | Qt::AlignLeft, text());
        break;
    }
    }
}

} // namespace ui
