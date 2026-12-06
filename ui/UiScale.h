#pragma once
// Co giãn giao diện theo cỡ cửa sổ (toàn màn hình thì thẻ HUD, chữ, nút, icon to lên theo tỉ lệ).
// Thiết kế gốc: cửa sổ 1024x640 = hệ số 1.0.
#include <QRegularExpression>
#include <QString>
#include <algorithm>
#include <cmath>

namespace ui {

// Hệ số theo cỡ cửa sổ: làm tròn bước 0.05, giới hạn 1.0 .. 2.5
inline double uiScaleFor(int width, int height) {
    const double s = std::min(width / 1024.0, height / 640.0);
    return std::clamp(std::round(s * 20.0) / 20.0, 1.0, 2.5);
}

// v * s, làm tròn; giữ nguyên 0
inline int scaled(int v, double s) { return v == 0 ? 0 : std::max(1, int(std::lround(v * s))); }

// Nhân mọi giá trị "NNpx" trong stylesheet với s (font-size, border, padding, radius...)
inline QString scaleQss(const QString& qss, double s) {
    static const QRegularExpression re(QStringLiteral("(\\d+(?:\\.\\d+)?)px"));
    QString out;
    out.reserve(qss.size() + 64);
    int last = 0;
    auto it = re.globalMatch(qss);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        out += qss.mid(last, m.capturedStart() - last);
        out += QString::number(int(std::lround(m.captured(1).toDouble() * s))) + QStringLiteral("px");
        last = m.capturedEnd();
    }
    out += qss.mid(last);
    return out;
}

} // namespace ui
