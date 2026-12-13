#include "GameView.h"
#include <QElapsedTimer>
#include <QMouseEvent>
#include <QPainter>
#include <algorithm>
#include <cmath>
#include <iterator>
#include "PixelTheme.h"
#include "core/Plant.h"

GameView::GameView(QWidget* parent) : GameView(QStringLiteral(":/assets/ui/background.png"), parent) {}

GameView::GameView(const QString& backgroundPath, QWidget* parent) : QWidget(parent) {
    m_defaultPath = backgroundPath;
    m_bg.load(backgroundPath);
    setMinimumSize(480, 270);
    m_waterTimer.setInterval(33);                          // ~30 khung/giây
    connect(&m_waterTimer, &QTimer::timeout, this, &GameView::tickWater);
    m_fertTimer.setInterval(16);
    connect(&m_fertTimer, &QTimer::timeout, this, &GameView::tickFertilize);
    m_shovelTimer.setInterval(16);                         // ~60 khung/giây cho chuyển động xẻng mượt
    connect(&m_shovelTimer, &QTimer::timeout, this, &GameView::tickShovel);
}

// ---- Hoạt ảnh tưới nước ----
namespace {
struct WaterStep { int frame; int ms; };
// 0 bình thẳng -> 1 nghiêng -> 2 nghiêng + giọt đầu -> 3,4,5 nước chảy (lặp 2 vòng) -> nghiêng về
const WaterStep kWaterSteps[] = {
    {0, 160}, {1, 160}, {2, 160},
    {3, 110}, {4, 110}, {5, 110}, {3, 110}, {4, 110}, {5, 110},
    {2, 140}, {1, 140}, {0, 140},
};
constexpr int kWaterPourStep = 3;          // bước đầu tiên có dòng nước
// Sprite water_N.png (đã thu nhỏ 0.6 so với ảnh gốc): điểm nước chạm đất nằm ở đây
constexpr double kWaterLandX = 25.8, kWaterLandY = 328.2;
constexpr double kWaterScale = 1.1;        // 1 px sprite = 1.1 px ảnh nền
constexpr double kWaterOffsetX = 15.0;    // nước rơi hơi lệch trái gốc cây để bình không che hết cây
}

void GameView::playWater() {
    if (m_waterTimer.isActive()) return;
    if (m_waterFrames.isEmpty()) {
        for (int i = 0; i < 6; ++i)
            m_waterFrames.push_back(QPixmap(QStringLiteral(":/assets/water/water_%1.png").arg(i)));
    }
    for (const QPixmap& f : m_waterFrames) {
        if (f.isNull()) {                      // chưa có ảnh: không hoạt ảnh, vẫn tưới được
            m_waterFrames.clear();
            emit waterPoured();
            emit wateringFinished();
            return;
        }
    }
    m_waterPoured = false;
    m_waterFrame = kWaterSteps[0].frame;
    m_waterClock.start();
    m_waterTimer.start();
    update();
}

void GameView::tickWater() {
    const qint64 t = m_waterClock.elapsed();
    qint64 acc = 0;
    int idx = -1;
    for (int i = 0; i < int(std::size(kWaterSteps)); ++i) {
        acc += kWaterSteps[i].ms;
        if (t < acc) { idx = i; break; }
    }
    if (idx < 0) {                             // hết hoạt ảnh
        m_waterTimer.stop();
        update();
        emit wateringFinished();
        return;
    }
    m_waterFrame = kWaterSteps[idx].frame;
    if (!m_waterPoured && idx >= kWaterPourStep) {
        m_waterPoured = true;
        emit waterPoured();
    }
    update();
}

// ---- Hoạt ảnh xẻng: 1 sprite, chuyển động nội suy giữa các khoá (góc xoay, độ nâng) + đất bắn ra ----
namespace {
constexpr double kShovelPx      = 240.0;   // chiều cao xẻng, px ảnh nền
constexpr int    kShovelHitMs   = 560;     // lúc lưỡi cắm xuống => dọn cây thật
constexpr int    kShovelTotalMs = 1250;
struct ShovelKey { int ms; double ang; double lift; };   // ang: độ, ngược chiều kim đồng hồ; lift: nâng, đơn vị = cỡ xẻng
const ShovelKey kShovelKeys[] = {
    {0, -10, 1.00}, {240, -28, 1.35},        // nâng lên, kéo ra sau
    {430, 34, 0.05}, {560, 40, -0.20},       // bổ xuống, cắm vào đất
    {820, 8, 0.45}, {1020, -22, 0.85},       // nạy đất lên, hất sang bên
    {1250, -30, 1.50},                       // rút lên và mờ dần
};
constexpr int kShovelKeyCount = int(sizeof(kShovelKeys) / sizeof(kShovelKeys[0]));

double smooth(double u) { return u * u * (3 - 2 * u); }

void shovelPose(int t, double& ang, double& lift) {
    t = std::clamp(t, 0, kShovelTotalMs);
    for (int i = 0; i + 1 < kShovelKeyCount; ++i) {
        const ShovelKey& a = kShovelKeys[i];
        const ShovelKey& b = kShovelKeys[i + 1];
        if (t > b.ms) continue;
        double u = double(t - a.ms) / double(b.ms - a.ms);
        u = (i == 1) ? u * u * u : smooth(u);             // đoạn bổ xuống: tăng tốc, như dồn lực
        ang  = a.ang + (b.ang - a.ang) * u;
        lift = a.lift + (b.lift - a.lift) * u;
        return;
    }
    ang = kShovelKeys[kShovelKeyCount - 1].ang;
    lift = kShovelKeys[kShovelKeyCount - 1].lift;
}
}  // namespace

void GameView::playShovel() {
    if (m_shovelTimer.isActive()) return;
    if (m_shovelPm.isNull()) m_shovelPm = QPixmap(QStringLiteral(":/assets/ui/icons/ui_shovel.png"));
    if (m_shovelPm.isNull()) {                      // chưa có ảnh: không hoạt ảnh, vẫn dọn cây được
        emit shovelHit();
        emit shovelFinished();
        return;
    }
    m_shovelHit = false;
    m_shovelClock.start();
    m_shovelTimer.start();
    update();
}

void GameView::tickShovel() {
    const qint64 t = m_shovelClock.elapsed();
    if (!m_shovelHit && t >= kShovelHitMs) {
        m_shovelHit = true;
        emit shovelHit();
    }
    if (t >= kShovelTotalMs) {
        m_shovelTimer.stop();
        update();
        emit shovelFinished();
        return;
    }
    update();
}

void GameView::drawShovelFx(QPainter& p, const ui::CoverMap& cm) {
    if (!m_shovelTimer.isActive() || m_shovelPm.isNull()) return;
    const int t = int(m_shovelClock.elapsed());
    const double S = kShovelPx * cm.scale;                  // cỡ xẻng trên màn hình
    const QPointF land = cm.toWidget(baseImg());            // điểm đất ở gốc cây

    double ang = 0, lift = 0;
    shovelPose(t, ang, lift);

    p.save();
    p.setRenderHint(QPainter::SmoothPixmapTransform, false);   // giữ pixel
    // Mờ dần ở 150ms cuối
    p.setOpacity(std::clamp((kShovelTotalMs - t) / 150.0, 0.0, 1.0));
    p.translate(land.x(), land.y() - lift * S);
    p.rotate(-ang);
    const double u = S / m_shovelPm.width();
    // Tâm xoay = mũi lưỡi xẻng (góc dưới trái của sprite 32x32, ~ (4, 28))
    p.drawPixmap(QRectF(-4 * u, -28 * u, m_shovelPm.width() * u, m_shovelPm.height() * u),
                 m_shovelPm, QRectF(m_shovelPm.rect()));
    p.restore();

    // Đất bắn ra: 2 đợt (lúc cắm xuống và lúc hất), bay theo đường parabol, vẽ bằng ô vuông
    struct Burst { int startMs; double ox, oy; double a0, a1; int n; };
    const Burst bursts[] = {
        {kShovelHitMs, 0.0, 0.0, -160.0, -20.0, 9},
        {900, 0.30, -0.45, -80.0, -10.0, 7},
    };
    const QColor soil[2] = {QColor("#7a5230"), QColor("#a06b3d")};
    const double side = std::max(3.0, S * 0.07);
    constexpr double kGravity = 4.5;                        // đơn vị cỡ xẻng / giây^2
    p.setPen(Qt::NoPen);
    for (const Burst& b : bursts) {
        if (t < b.startMs) continue;
        const double tau = (t - b.startMs) / 1000.0;
        if (tau > 0.75) continue;
        for (int i = 0; i < b.n; ++i) {
            const double a = (b.a0 + (b.a1 - b.a0) * i / std::max(1, b.n - 1) + ((i * 37) % 11 - 5)) * 3.14159265358979 / 180.0;
            const double spd = 0.9 + ((i * 53) % 7) * 0.12;
            const double x = b.ox + std::cos(a) * spd * tau;
            const double y = b.oy + std::sin(a) * spd * tau + 0.5 * kGravity * tau * tau;
            p.setBrush(soil[i % 2]);
            p.drawRect(QRectF(land.x() + x * S - side / 2, land.y() + y * S - side / 2, side, side));
        }
    }
}

// ---- Hoạt ảnh bón phân: 1 sprite bao phân, mọi chuyển động tính theo thời gian bằng code ----
namespace {
constexpr int kFertLandMs  = 820;    // hạt đầu tiên chạm đất: lúc này mới cộng phân thật
constexpr int kFertTotalMs = 1750;
constexpr double kFertScale = 2.0;   // đơn vị hiệu ứng D = kFertScale x cạnh sprite cây

// Tiến độ 0..1 của đoạn [from, to] tại thời điểm t
double phase(int t, int from, int to) { return std::clamp(double(t - from) / (to - from), 0.0, 1.0); }

// Cắt riêng bao phân đứng thẳng (khung thứ 2 của dải ảnh) và bỏ viền trong suốt
QPixmap loadFertBag() {
    const QImage strip(QStringLiteral(":/assets/effects/fertilize_fx.png"));
    const int h = strip.height();
    if (strip.isNull() || strip.width() < 2 * h) return QPixmap();
    const QImage cell = strip.copy(h, 0, h, h).convertToFormat(QImage::Format_ARGB32);
    QRect box;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < h; ++x)
            if (qAlpha(cell.pixel(x, y)) > 40) box |= QRect(x, y, 1, 1);
    return QPixmap::fromImage(cell.copy(box));
}
}  // namespace

void GameView::playFertilize() {
    if (m_fertTimer.isActive()) return;
    if (m_fertBag.isNull()) m_fertBag = loadFertBag();
    if (m_fertBag.isNull()) {                      // chưa có ảnh: không hoạt ảnh, vẫn bón được
        emit fertilizerLanded();
        emit fertilizingFinished();
        return;
    }
    m_fertLanded = false;
    m_fertClock.start();
    m_fertTimer.start();
    update();
}

void GameView::tickFertilize() {
    const qint64 t = m_fertClock.elapsed();
    if (!m_fertLanded && t >= kFertLandMs) {
        m_fertLanded = true;
        emit fertilizerLanded();
    }
    if (t >= kFertTotalMs) m_fertTimer.stop();
    update();
    if (!m_fertTimer.isActive()) emit fertilizingFinished();
}

void GameView::drawFertilizeFx(QPainter& p, const QRect& sr) {
    if (!m_fertTimer.isActive() || m_fertBag.isNull()) return;
    const int t = int(m_fertClock.elapsed());
    const double D = sr.width() * kFertScale;
    const QPointF ground(sr.center().x(), sr.bottom());
    const double px = std::max(2.0, D / 90.0);     // cỡ 1 "pixel" của hạt và tia sáng

    p.save();
    p.setPen(Qt::NoPen);

    // Đống phân: lớn dần khi hạt rơi xuống, sau đó lún vào đất
    const double grow = smooth(phase(t, kFertLandMs, 1100));
    const double sink = smooth(phase(t, 1200, 1550));
    if (grow > 0 && sink < 1) {
        p.setOpacity(1.0 - sink);
        const double w = D * 0.24 * grow, h = D * 0.07 * grow * (1.0 - sink);
        p.setBrush(QColor("#7a4a2a"));
        p.drawRect(QRectF(ground.x() - w / 2, ground.y() - h * 0.45, w, h * 0.45));
        p.setBrush(QColor("#a8663a"));
        p.drawRect(QRectF(ground.x() - w * 0.3, ground.y() - h, w * 0.6, h * 0.55));
    }

    // Hạt phân: mỗi hạt rời miệng bao ở một thời điểm riêng, rơi nhanh dần
    p.setOpacity(1.0);
    const QPointF mouth = ground + QPointF(0.05 * D, -0.36 * D);
    for (int i = 0; i < 22; ++i) {
        const double u = (t - (520 + i * 22)) / 300.0;      // 0 = ở miệng bao, 1 = chạm đất
        if (u < 0 || u > 1) continue;
        const double endX = ground.x() + ((i * i * 7 + i * 3) % 13 - 6) * D * 0.012;
        const double x = mouth.x() + (endX - mouth.x()) * u;
        const double y = mouth.y() + (ground.y() - mouth.y()) * (0.25 * u + 0.75 * u * u);
        p.setBrush(QColor(i % 2 ? "#b0413a" : "#d96b4a"));
        p.drawRect(QRectF(x - px, y - px, 2 * px, 2 * px));
    }

    // Bao phân: trượt vào -> nghiêng (lắc nhẹ khi đổ) -> dựng lại -> bay lên và mờ dần
    const double in   = smooth(phase(t, 0, 300));
    const double tilt = smooth(phase(t, 250, 560)) - smooth(phase(t, 1040, 1300));
    const double out  = smooth(phase(t, 1180, 1420));
    if (out < 1) {
        const double shake = (t > 560 && t < 1040) ? std::sin((t - 560) / 28.0) * 4.0 : 0.0;
        const double h = D * 0.38;
        const double w = h * m_fertBag.width() / m_fertBag.height();
        p.save();
        p.setOpacity(in * (1.0 - out));
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        p.translate(ground.x() + D * (0.20 + 0.14 * (1.0 - in)),
                    ground.y() - D * (0.48 + 0.10 * (1.0 - in) + 0.15 * out));
        p.rotate(-130.0 * tilt + shake);                     // âm = miệng bao quay xuống bên trái
        p.drawPixmap(QRectF(-w / 2, -h / 2, w, h), m_fertBag, QRectF(m_fertBag.rect()));
        p.restore();
    }

    // Tia sáng dấu "+": xuất hiện so le, bay lên, nở ra rồi thu lại
    const QColor glow[3] = {QColor("#a8f0c8"), QColor("#fff3a8"), QColor("#bfe4ff")};
    for (int i = 0; i < 14; ++i) {
        const double u = (t - (1100 + (i * 5 % 14) * 18)) / 400.0;
        if (u <= 0 || u >= 1) continue;
        const double size = std::sin(u * 3.14159265358979);
        const double x = ground.x() + (i - 6.5) * D * 0.032;
        const double y = ground.y() - D * (0.04 + ((i * 29) % 13) * 0.016 + 0.18 * u);
        const double arm = px * (1.0 + 2.0 * size);
        p.setOpacity(size);
        p.setBrush(glow[i % 3]);
        p.drawRect(QRectF(x - arm, y - px / 2, 2 * arm, px));
        p.drawRect(QRectF(x - px / 2, y - arm, px, 2 * arm));
    }
    p.restore();
}

void GameView::setBackground(const QString& resPath) {
    const bool usable = !resPath.isEmpty() && !QPixmap(resPath).isNull();
    m_customBg = usable;
    m_bg.load(usable ? resPath : m_defaultPath);
    update();
}

void GameView::setCleanBackground(const QString& resPath) {
    m_cleanBg.load(resPath);
    update();
}

void GameView::setPotSkin(const QString& resPath, double rimRow, double hangLift) {
    if (resPath == m_potPath && rimRow == m_rimRow && hangLift == m_hangLift) return;
    m_potPath = resPath;
    m_rimRow = rimRow;
    m_hangLift = hangLift;
    m_potPm = QPixmap(resPath);       // không đọc được ảnh => về chậu vẽ sẵn trong nền
    measureRim();
    update();
}

// Độ rộng miệng chậu khác nhau tuỳ skin (thỏ ~90% sprite, capybara ~78%...): đo thẳng từ ảnh để móc dây đúng mép chậu
void GameView::measureRim() {
    m_rimL = 0;
    m_rimR = std::max(0, m_potPm.width() - 1);
    if (m_potPm.isNull()) return;
    const QImage img = m_potPm.toImage().convertToFormat(QImage::Format_ARGB32);
    const int row = std::clamp(int(m_rimRow), 0, img.height() - 1);
    int l = -1, r = -1;
    for (int x = 0; x < img.width(); ++x)
        if (qAlpha(img.pixel(x, row)) > 40) { if (l < 0) l = x; r = x; }
    if (l >= 0) { m_rimL = l; m_rimR = r; }
}

void GameView::setHanging(const QString& ropeResPath) {
    m_ropePm = ropeResPath.isEmpty() ? QPixmap() : QPixmap(ropeResPath);
    update();
}

namespace {
constexpr double kFloorY  = 684.0 / 768.0;   // chậu đứng: đáy chậu chạm đường sàn
constexpr double kHangRim = 470.0 / 768.0;   // chậu treo: miệng chậu (nơi dây kết thúc, gốc cây đứng)
}

// Chậu nào cũng rộng tối đa ~30% ảnh, cao tối đa ~68%, và không phóng quá cỡ 1 ô pixel của nền (ảnh 1376 rộng = 128 ô)
double GameView::potScaleImg() const {
    const QSize img = m_bg.imageSize();
    const double unit = img.width() / 128.0;
    const double byW = 0.305 * img.width()  / std::max(1, m_potPm.width());
    const double byH = 0.677 * img.height() / std::max(1, m_potPm.height());
    return std::min({unit, byW, byH});
}

double GameView::potTopImg() const {
    const QSize img = m_bg.imageSize();
    const double s = potScaleImg();
    // Dây luôn kết thúc ở kHangRim; chậu được nâng lên m_hangLift hàng pixel để móc dây khuất sau thân chậu
    if (hanging()) return img.height() * kHangRim - (m_rimRow + m_hangLift) * s;
    return img.height() * kFloorY - m_potPm.height() * s;                  // đáy chậu chạm sàn
}

QPointF GameView::baseImg() const {
    const QSize img = m_bg.imageSize();
    if (!skinVisible()) return QPointF(m_base.x() * img.width(), m_base.y() * img.height());
    return QPointF(img.width() * 0.5, potTopImg() + m_rimRow * potScaleImg());
}

QRect GameView::potSkinRect(const ui::CoverMap& cm) const {
    const QSize img = m_bg.imageSize();
    const double s = potScaleImg();
    const double w = m_potPm.width() * s, h = m_potPm.height() * s;
    return cm.toWidget(QRectF(img.width() * 0.5 - w / 2, potTopImg(), w, h)).toAlignedRect();
}

void GameView::enablePot(const QPointF& baseCenter, double spriteWidth) {
    m_potEnabled = true;
    m_base = baseCenter;
    m_spriteW = spriteWidth;
    setMouseTracking(true);
    update();
}

void GameView::setPlant(const pg::Plant* plant) {
    m_plant = plant;
    update();
}

QRect GameView::spriteRect(const ui::CoverMap& cm) const {
    const QSize img = m_bg.imageSize();
    const QPointF base = cm.toWidget(baseImg());
    const double side = m_spriteW * img.width() * cm.scale;   // sprite vuông
    return QRectF(base.x() - side / 2, base.y() - side, side, side).toAlignedRect();
}

QRect GameView::potArea(const ui::CoverMap& cm) const {
    // Cây + thân chậu (chậu rộng ~27% ảnh, sâu ~37% chiều cao ảnh tính từ miệng chậu)
    const QSize img = m_bg.imageSize();
    const QRect sr = spriteRect(cm);
    if (skinVisible()) return potSkinRect(cm).united(sr);
    const int halfW = int(0.133 * img.width() * cm.scale);
    const int bottom = sr.bottom() + int(0.375 * img.height() * cm.scale);
    return QRect(sr.center().x() - halfW, sr.top(), halfW * 2, bottom - sr.top());
}

QPixmap GameView::spriteFor(const pg::Plant& plant) {
    const QString path = QString::fromStdString(pg::framePath(plant.species(), plant.frameIndex()));
    const QString key = plant.isWithered() ? path + QStringLiteral("#w") : path;
    auto it = m_spriteCache.constFind(key);
    if (it != m_spriteCache.constEnd()) return *it;
    QPixmap pm(path);
    if (plant.isWithered() && !pm.isNull()) pm = ui::theme::witheredCopy(pm);   // cây héo: xám nâu
    m_spriteCache.insert(key, pm);
    return pm;
}

void GameView::paintEvent(QPaintEvent*) {
    QPainter p(this);
    if (m_potEnabled && useCleanBg()) m_cleanBg.paint(p, size());   // nền không chậu, skin vẽ lên
    else                              m_bg.paint(p, size());
    if (!m_potEnabled) return;

    const ui::CoverMap cm = m_bg.map(size());
    const QRect sr = spriteRect(cm);

    if (skinVisible()) {
        p.setRenderHint(QPainter::SmoothPixmapTransform, false);   // nearest-neighbor, giữ pixel
        if (hanging()) {   // dây vẽ TRƯỚC chậu và cây: từ trần (y=0) xuống miệng chậu, rộng bằng chậu
            const QSize img = m_bg.imageSize();
            // Sprite dây: tâm 2 móc nằm ở ~4% mỗi bên => rộng = (độ rộng miệng chậu) / 0.92 để móc rơi đúng mép chậu
            const double s = potScaleImg();
            const double x0 = img.width() * 0.5 - m_potPm.width() * s / 2;           // mép trái sprite chậu
            const double cx = x0 + (m_rimL + m_rimR + 1) * 0.5 * s;                  // tâm miệng chậu
            const double w  = (m_rimR - m_rimL + 1) * s / 0.92;
            const QRectF ropeImg(cx - w / 2, 0, w, img.height() * kHangRim);
            p.drawPixmap(cm.toWidget(ropeImg).toAlignedRect(), m_ropePm);
        }
        p.drawPixmap(potSkinRect(cm), m_potPm);
    }

    if (!m_plant) {   // chậu trống: gợi ý bấm để gieo hạt
        ui::theme::drawChip(p, QPoint(sr.center().x(), sr.top() + sr.height() * 3 / 4),
                            QStringLiteral("+ Plant"), rect());
        drawShovelFx(p, cm);                       // cây vừa bị dọn: hoạt ảnh xẻng vẫn chạy nốt
        return;
    }

    p.setRenderHint(QPainter::SmoothPixmapTransform, false);   // nearest-neighbor, giữ pixel
    const QPixmap pm = spriteFor(*m_plant);
    if (!pm.isNull()) p.drawPixmap(sr, pm);

    // Sâu: toạ độ chuẩn hoá 0..1 theo vùng sprite
    const int iconScale = qMax(2, sr.width() / 100);
    const QPixmap bug = ui::theme::icon(QStringLiteral("bug"), iconScale);
    for (const pg::Pest& pest : m_plant->pests()) {
        p.drawPixmap(sr.x() + int(pest.x * sr.width()) - bug.width() / 2,
                     sr.y() + int(pest.y * sr.height()) - bug.height() / 2, bug);
    }

    // Bình tưới: đặt sao cho điểm nước chạm đất của sprite trùng gốc cây
    if (m_waterTimer.isActive() && m_waterFrame < m_waterFrames.size()) {
        const QPixmap& f = m_waterFrames[m_waterFrame];
        const double s = cm.scale * kWaterScale;
        const QPointF land = cm.toWidget(baseImg() + QPointF(kWaterOffsetX, 0.0));
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);    // sprite đã lấy mẫu mịn, không cần nearest
        p.drawPixmap(QRectF(land.x() - kWaterLandX * s, land.y() - kWaterLandY * s,
                            f.width() * s, f.height() * s), f, QRectF(f.rect()));
    }

    drawFertilizeFx(p, sr);      // vẽ đè lên cây

    drawShovelFx(p, cm);
}

void GameView::mousePressEvent(QMouseEvent* e) {
    if (!m_potEnabled || e->button() != Qt::LeftButton) return QWidget::mousePressEvent(e);
    if (m_shovelTimer.isActive()) return;           // đang đào: bỏ qua thao tác lên chậu

    const ui::CoverMap cm = m_bg.map(size());
    const QRect sr = spriteRect(cm);
    const QPointF pos = e->position();

    if (m_plant) {   // sâu ưu tiên (con nằm trên cùng được thử trước)
        const int iconScale = qMax(2, sr.width() / 100);
        const double half = 6 * iconScale + 6;
        const auto& pests = m_plant->pests();
        for (int i = int(pests.size()) - 1; i >= 0; --i) {
            const QPointF c(sr.x() + pests[i].x * sr.width(), sr.y() + pests[i].y * sr.height());
            if (std::abs(pos.x() - c.x()) <= half && std::abs(pos.y() - c.y()) <= half) {
                emit pestClicked(i);
                return;
            }
        }
    }
    if (potArea(cm).contains(pos.toPoint())) {
        if (m_plant) emit plantClicked();
        else         emit emptyPotClicked();
    }
}

void GameView::mouseMoveEvent(QMouseEvent* e) {
    if (m_potEnabled && potArea(m_bg.map(size())).contains(e->position().toPoint()))
        setCursor(Qt::PointingHandCursor);
    else
        unsetCursor();
    QWidget::mouseMoveEvent(e);
}
