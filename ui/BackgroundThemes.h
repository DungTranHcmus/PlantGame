#pragma once
// Bộ ảnh nền theo Background đang trang bị (chỉ là dữ liệu hiển thị, không thuộc core/).
// Mua 1 Background ở Shop => đổi cả 3 màn: Login, Chọn slot, Màn chơi.
// Thêm bộ nền mới: bỏ ảnh vào assets/backgrounds/, thêm 1 khối vào themeFor() bên dưới.
#include <QRectF>
#include <QString>
#include <array>
#include <string>
#include "core/Garden.h"

namespace ui {

struct BackgroundTheme {
    QString login;    // ảnh nền màn đăng nhập
    QString slotsBg;  // ảnh nền màn chọn slot
    QString play;     // ảnh nền màn chơi (không có chậu, chậu do game vẽ). Rỗng = ảnh mặc định của GameView
    QString rope;     // sprite dây treo; rỗng = chậu đứng trên sàn, có = chậu treo từ trần
    // 5 vùng bấm trên ảnh `slots` (1376x768, pixel ảnh gốc): x, y, rộng, cao. Thứ tự = thứ tự slot.
    std::array<QRectF, pg::cfg::kMaxSlots> hotspots;
};

// Nền mặc định (tường tím): giống hệt trước khi có Background nào được trang bị
inline const BackgroundTheme& defaultTheme() {
    static const BackgroundTheme t{
        QStringLiteral(":/assets/ui/background.png"),
        QStringLiteral(":/assets/ui/bg_slots.png"),
        QString(), QString(),
        {{ {455, 90, 75, 72}, {660, 88, 92, 74}, {435, 218, 78, 64}, {562, 202, 85, 80}, {562, 312, 78, 106} }}};
    return t;
}

// bgId: id Background đang trang bị ("bg_default" hoặc id lạ => nền mặc định)
inline const BackgroundTheme& themeFor(const std::string& bgId) {
    static const BackgroundTheme greenhouse{
        QStringLiteral(":/assets/backgrounds/greenhouse.png"),
        QStringLiteral(":/assets/backgrounds/greenhouse_slots.png"),
        QStringLiteral(":/assets/backgrounds/greenhouse_play.png"),
        QStringLiteral(":/assets/backgrounds/greenhouse_rope.png"),
        {{ {372, 238, 112, 118}, {512, 332, 122, 120}, {665, 225, 172, 160},
           {838, 342, 132, 150}, {1030, 215, 138, 178} }}};
    if (bgId == "bg_greenhouse") return greenhouse;
    return defaultTheme();
}

} // namespace ui
