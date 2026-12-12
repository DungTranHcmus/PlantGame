#include "AchievementToast.h"
#include <QEvent>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPen>
#include <QRadialGradient>
#include <algorithm>
#include <cmath>
#include "PixelTheme.h"

namespace ui {
namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr int kInMs = 380;          // hien ra (co hieu ung "nay" nhe)
constexpr int kOutMs = 500;         // mo dan + troi len
constexpr int kHoldFirstMs = 2800;  // thoi gian giu khi chi con 1 thong bao
constexpr int kHoldQueuedMs = 1500; // ngan hon khi con thong bao khac dang cho
constexpr int kGapMs = 150;
constexpr double kTextY = 0.31;     // vi tri doc (ti le chieu cao cua so), theo anh mau

double easeOutBack(double t) {
    constexpr double c1 = 1.70158, c3 = c1 + 1.0;
    const double u = t - 1.0;
    return 1.0 + c3 * u * u * u + c1 * u * u;
}

// Ngoi sao 4 canh (tia sang)
QPainterPath starPath(double outer, double inner) {
    QPainterPath path;
    for (int i = 0; i < 8; ++i) {
        const double a = kPi / 4.0 * i - kPi / 2.0;
        const double r = (i % 2 == 0) ? outer : inner;
        const QPointF pt(std::cos(a) * r, std::sin(a) * r);
        if (i == 0) path.moveTo(pt); else path.lineTo(pt);
    }
    path.closeSubpath();
    return path;
}

} // namespace

AchievementToast::AchievementToast(QWidget* host) : QWidget(host) {
    setAttribute(Qt::WA_TransparentForMouseEvents);   // chuot di xuyen qua
    setFocusPolicy(Qt::NoFocus);
    hide();
    host->installEventFilter(this);
    setGeometry(host->rect());

    m_timer.setInterval(16);                          // ~60 fps khi dang hien
    connect(&m_timer, &QTimer::timeout, this, &AchievementToast::tick);
}

bool AchievementToast::eventFilter(QObject* watched, QEvent* e) {
    if (watched == parentWidget() && e->type() == QEvent::Resize) {
        setGeometry(parentWidget()->rect());
        if (m_active) raise();
    }
    return QWidget::eventFilter(watched, e);
}

void AchievementToast::push(const QString& achievementName) {
    m_queue.push_back(achievementName);
    if (!m_active && !m_timer.isActive()) startNext();
}

void AchievementToast::clear() {
    m_queue.clear();
    m_active = false;
    m_timer.stop();
    hide();
}

void AchievementToast::startNext() {
    if (m_queue.isEmpty()) { m_active = false; m_timer.stop(); hide(); return; }
    m_current = m_queue.takeFirst();
    m_cacheKey.clear();                               // chu moi => dung lai pixmap
    m_holdMs = m_queue.isEmpty() ? kHoldFirstMs : kHoldQueuedMs;
    m_active = true;
    setGeometry(parentWidget()->rect());
    raise();
    show();
    m_clock.start();
    m_timer.start();
    emit started(m_current);
    update();
}

void AchievementToast::tick() {
    if (m_active) {
        if (m_clock.elapsed() >= kInMs + m_holdMs + kOutMs) {
            m_active = false;
            m_gapLeftMs = kGapMs;
            m_clock.start();
            update();                                    // ve lai 1 lan cho sach
        } else {
            if (m_dirty.isEmpty()) update(); else update(m_dirty);   // chi ve lai vung thong bao, khong ve ca cua so
        }
    } else {
        if (m_clock.elapsed() >= m_gapLeftMs) startNext();
    }
}

// Chu + vien + dong goi y chi ve 1 lan vao pixmap (moi khung hinh chi con ve lai pixmap + tia sang):
// truoc day moi khung hinh dung lai duong vien chu 3 lan nen hoi nang.
void AchievementToast::rebuildCache(double px, qreal dpr, const QString& key) {
    const QString text = tr("New Achievement Unlock: %1").arg(m_current);
    const QString hintText = tr("Open your profile > Achievements to claim your reward");

    QPainterPath title;
    title.addText(0, 0, theme::font(static_cast<int>(px), true), text);
    m_titleRect = title.boundingRect();

    QPainterPath hint;
    hint.addText(0, 0, theme::font(std::max(12, static_cast<int>(px * 0.46)), true), hintText);
    const QRectF hb = hint.boundingRect();
    hint.translate(m_titleRect.center().x() - hb.center().x(), m_titleRect.bottom() + px * 1.0);

    m_cacheRect = m_titleRect.united(hint.boundingRect()).adjusted(-px * 0.3, -px * 0.3, px * 0.3, px * 0.4);
    m_cache = QPixmap((m_cacheRect.size() * dpr).toSize());
    m_cache.setDevicePixelRatio(dpr);
    m_cache.fill(Qt::transparent);

    QPainter c(&m_cache);
    c.setRenderHint(QPainter::Antialiasing);
    c.translate(-m_cacheRect.topLeft());
    c.setBrush(Qt::NoBrush);
    c.setPen(QPen(QColor(10, 70, 40, 150), px * 0.30, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));   // bong
    c.drawPath(title.translated(0, px * 0.09));
    c.setPen(QPen(Qt::white, px * 0.22, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));                 // vien trang
    c.drawPath(title);
    QLinearGradient fill(0, m_titleRect.top(), 0, m_titleRect.bottom());
    fill.setColorAt(0.0, QColor(0x55, 0xE0, 0x8A));
    fill.setColorAt(1.0, QColor(0x1E, 0xB0, 0x5C));
    c.setPen(Qt::NoPen);
    c.setBrush(fill);
    c.drawPath(title);                                                                                // ruot xanh
    c.setBrush(Qt::NoBrush);
    c.setPen(QPen(QColor(10, 70, 40, 200), px * 0.16, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    c.drawPath(hint);
    c.setPen(Qt::NoPen);
    c.setBrush(Qt::white);
    c.drawPath(hint);
    c.end();

    // Vung can ve lai moi khung hinh (toa do cua so): chu + tia sang trai + phan phong to/troi len
    const QPointF center(width() / 2.0, height() * kTextY);
    const QRectF all = m_cacheRect.united(QRectF(m_titleRect.left() - px * 2.0, m_titleRect.top() - px * 1.9,
                                                 px * 4.0, px * 4.0));
    const QRectF rel = all.translated(-m_titleRect.center());
    m_dirty = QRectF(rel.left() * 1.2, rel.top() * 1.2 - height() * 0.03, rel.width() * 1.2, rel.height() * 1.2 + height() * 0.06)
                  .translated(center).toAlignedRect().adjusted(-4, -4, 4, 4);
    m_cacheKey = key;
}

void AchievementToast::paintEvent(QPaintEvent*) {
    if (!m_active) return;

    const double t = static_cast<double>(m_clock.elapsed());
    double alpha = 1.0, scale = 1.0, rise = 0.0;
    if (t < kInMs) {
        const double k = t / kInMs;
        alpha = std::min(1.0, k * 1.6);
        scale = 0.55 + 0.45 * easeOutBack(k);
    } else if (t > kInMs + m_holdMs) {
        const double k = std::clamp((t - kInMs - m_holdMs) / kOutMs, 0.0, 1.0);
        alpha = 1.0 - k;
        rise = -k * height() * 0.025;
    }

    const double px = std::clamp(height() * 0.046, 22.0, 66.0);       // co chu theo cua so
    const qreal dpr = devicePixelRatioF();
    const QString key = QStringLiteral("%1|%2|%3|%4|%5")
                            .arg(m_current).arg(px).arg(dpr).arg(width()).arg(height());
    if (key != m_cacheKey) rebuildCache(px, dpr, key);

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.setOpacity(alpha);

    p.translate(width() / 2.0, height() * kTextY + rise);
    p.scale(scale, scale);
    p.translate(-m_titleRect.center());

    // --- tia sang vang o goc tren-trai chu (nhap nhay nhe) ---
    {
        const double pulse = 0.5 + 0.5 * std::sin(t / 140.0);
        const QPointF c(m_titleRect.left() + px * 0.15, m_titleRect.top() + px * 0.1);
        QRadialGradient glow(c, px * 1.7);
        glow.setColorAt(0.0, QColor(255, 226, 120, static_cast<int>(210 + 35 * pulse)));
        glow.setColorAt(0.35, QColor(255, 200, 60, 90));
        glow.setColorAt(1.0, QColor(255, 200, 60, 0));
        p.setPen(Qt::NoPen);
        p.setBrush(glow);
        p.drawEllipse(c, px * 1.7, px * 1.7);

        p.save();
        p.translate(c);
        p.rotate(std::sin(t / 260.0) * 10.0);
        p.setPen(QPen(QColor(0xC7, 0x8F, 0x0A), std::max(1.0, px * 0.05), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(QColor(255, 244, 190));
        p.drawPath(starPath(px * (0.95 + 0.1 * pulse), px * 0.17));
        p.rotate(45);
        p.drawPath(starPath(px * 0.45, px * 0.1));
        p.restore();
    }

    p.drawPixmap(m_cacheRect.topLeft(), m_cache);
}

} // namespace ui
