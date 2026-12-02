// Icon pixel-art 12x12 ve bang chuoi ky tu - khong can file anh.
// Bang mau: moi ky tu la 1 mau (xem kPalette). Dau "." la trong suot.
// Muon them icon: them 1 muc vao kIcons (dung 12 hang x 12 cot).
#include "PixelTheme.h"
#include <QByteArray>
#include <QHash>
#include <QImage>

namespace ui::theme {
namespace {

struct PaletteEntry { char key; unsigned rgb; };
const PaletteEntry kPalette[] = {
    {'k', 0x1D4D3C},
    {'r', 0xE8587A},
    {'p', 0xFFB3C6},
    {'b', 0x3B8FD6},
    {'B', 0x9BD8F7},
    {'g', 0x3FAE5A},
    {'G', 0x9BE58F},
    {'y', 0xF5C518},
    {'Y', 0xC78F0A},
    {'o', 0xF08A24},
    {'O', 0xFFB86B},
    {'w', 0xFFFFFF},
    {'n', 0x8A5A2B},
    {'N', 0xC58B4E},
    {'s', 0x7F9AA0},
    {'S', 0xC9DADC},
    {'m', 0x2B8A69},
    {'M', 0x8FE3C2},
};

struct IconDef { const char* name; const char* rows[12]; };
const IconDef kIcons[] = {
    {"heart", {
        "............",
        "..kkk..kkk..",
        ".krrrkkrrrk.",
        "krpprrrrrrrk",
        "krpprrrrrrrk",
        "krrrrrrrrrrk",
        ".krrrrrrrrk.",
        "..krrrrrrk..",
        "...krrrrk...",
        "....krrk....",
        ".....kk.....",
        "............"
    }},
    {"drop", {
        ".....kk.....",
        ".....kk.....",
        "....kBBk....",
        "....kBBk....",
        "...kBBBBk...",
        "..kBBBBBBk..",
        "..kBwbbbbk..",
        ".kBwbbbbbbk.",
        ".kBwbbbbbbk.",
        ".kbbbbbbbbk.",
        "..kbbbbbbk..",
        "...kkkkkk..."
    }},
    {"leaf", {
        "........kkk.",
        "......kkGGGk",
        "....kkGGGGgk",
        "...kGGGGGggk",
        "..kGGGGGgggk",
        "..kGGGGggggk",
        ".kGGGggggkk.",
        ".kGGgggkk...",
        "kkGggkk.....",
        "kNkkk.......",
        "N...........",
        "............"
    }},
    {"coin", {
        "....kkkk....",
        "..kkyyyykk..",
        ".kyyyYYyyyk.",
        ".kyyYyyYyyk.",
        "kyyyYyyyyyyk",
        "kyyyYyyyyyyk",
        "kyyyYyyyyyyk",
        "kyyyYyyyyyyk",
        ".kyyYyyYyyk.",
        ".kyyyYYyyyk.",
        "..kkyyyykk..",
        "....kkkk...."
    }},
    {"bag", {
        "....kkkk....",
        "...kn..nk...",
        "...kn..nk...",
        "..kkkkkkkk..",
        ".kooooooook.",
        ".koOOooOOok.",
        ".kooYYYYook.",
        ".kooYkkYook.",
        ".kooYYYYook.",
        ".kooooooook.",
        "..kkkkkkkk..",
        "............"
    }},
    {"shop", {
        ".kkkkkkkkkk.",
        "kroroorooro.",
        "krwrwwrwwrwk",
        "krwrwwrwwrwk",
        "kkkkkkkkkkkk",
        ".kNNNNNNNNk.",
        ".kNkkkNyyNk.",
        ".kNkBkNyyNk.",
        ".kNkBkNNNNk.",
        ".kNkkkNNNNk.",
        ".kkkkkkkkkk.",
        "............"
    }},
    {"brush", {
        ".........kk.",
        "........kook",
        ".......kookk",
        "......kookk.",
        ".....kookk..",
        "....kookk...",
        "...kBBkk....",
        "..kBbbk.....",
        ".kBbbk......",
        "kBbbk.......",
        "kkkk........",
        "............"
    }},
    {"gear", {
        ".....kk.....",
        "..kk.ss.kk..",
        ".kssksskssk.",
        "..kssssssk..",
        ".kssk..kssk.",
        "kssss..sssk.",
        "ksss....sssk",
        ".kssk..kssk.",
        "..kssssssk..",
        ".kssksskssk.",
        "..kk.ss.kk..",
        ".....kk....."
    }},
    {"sun", {
        ".....y......",
        "..y..y..y...",
        "...y....y...",
        "....kkkk....",
        ".y.kyyyyk.y.",
        "yyykyyyyykyy",
        ".y.kyyyyk.y.",
        "....kkkk....",
        "...y....y...",
        "..y..y..y...",
        ".....y......",
        "............"
    }},
    {"can", {
        "............",
        ".......kk...",
        "..kk...kbk..",
        ".kBBkkkkbbk.",
        "kBBBBBBBbbk.",
        "kBwBBBBBbbk.",
        "kBwBBBBBbbk.",
        ".kBBBBBBbbk.",
        ".kbbbbbbbbk.",
        "..kkkkkkkk..",
        "............",
        "............"
    }},
    {"sack", {
        "...kkkkkk...",
        "....kyyk....",
        "...kyyyyk...",
        "..knnnnnnk..",
        ".knNNNNNNnk.",
        ".knNkGGkNnk.",
        ".knNkGGkNnk.",
        ".knNNkkNNnk.",
        ".knNNNNNNnk.",
        ".knnnnnnnnk.",
        "..kkkkkkkk..",
        "............"
    }},
    {"bug", {
        "............",
        "...k....k...",
        "....k..k....",
        "...kkkkkk...",
        "..krrrrrrk..",
        ".krkrrrrkrk.",
        ".krrrkkrrrk.",
        ".krkrrrrkrk.",
        "..krrrrrrk..",
        ".k.kkkkkk.k.",
        "............",
        "............"
    }},
    {"sprout", {
        "............",
        "..GGg..gGG..",
        ".GGGgkkgGGG.",
        ".kGGgkkgGGk.",
        "..kkgkkgkk..",
        ".....kk.....",
        ".....kk.....",
        ".....kk.....",
        "....kkkk....",
        "...kNNNNk...",
        "..kNNNNNNk..",
        "..kkkkkkkk.."
    }},
    {"lock", {
        "....kkkk....",
        "...ks..sk...",
        "...ks..sk...",
        "...ks..sk...",
        ".kkkkkkkkkk.",
        ".kyyyyyyyyk.",
        ".kyyyyyyyyk.",
        ".kyyykkyyyk.",
        ".kyyykkyyyk.",
        ".kyyyyyyyyk.",
        ".kkkkkkkkkk.",
        "............"
    }},
};

unsigned colorOf(char c) {
    for (const auto& e : kPalette) if (e.key == c) return e.rgb;
    return 0;
}

} // namespace

QPixmap icon(const QString& name, int scale) {
    static QHash<QString, QPixmap> cache;
    const QString key = name + QLatin1Char('@') + QString::number(scale);
    auto it = cache.constFind(key);
    if (it != cache.constEnd()) return *it;

    QImage img(12, 12, QImage::Format_ARGB32);
    img.fill(Qt::transparent);
    const QByteArray want = name.toLatin1();
    for (const auto& def : kIcons) {
        if (want != def.name) continue;
        for (int y = 0; y < 12; ++y)
            for (int x = 0; x < 12; ++x) {
                const char c = def.rows[y][x];
                if (c != '.') img.setPixel(x, y, 0xFF000000u | colorOf(c));
            }
        break;
    }
    // Phong to kieu "nearest" de giu net pixel
    QPixmap pm = QPixmap::fromImage(img.scaled(12 * scale, 12 * scale, Qt::IgnoreAspectRatio, Qt::FastTransformation));
    cache.insert(key, pm);
    return pm;
}

} // namespace ui::theme
