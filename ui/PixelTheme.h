#pragma once
// Theme pixel-art dung chung cho toan bo GUI: mau, font, ve panel, icon.
// Muon doi giao dien: chi sua file nay (va PixelTheme.cpp).
#include <QColor>
#include <QFont>
#include <QPixmap>
#include <QRect>
#include <QString>

class QPainter;

namespace ui::theme {

// ---- Bang mau (lay theo anh mau: tong xanh mint) ----
inline const QColor kOutline   {0x1F, 0x6F, 0x55};   // vien ngoai dam
inline const QColor kPanelFill {0xA6, 0xE8, 0xCC};   // nen panel
inline const QColor kPanelLight{0xD6, 0xF8, 0xE8};   // vach sang tren cung
inline const QColor kPanelShade{0x7F, 0xD1, 0xB0};   // mep toi phia duoi (tao do noi)
inline const QColor kPanelPale {0xDF, 0xF7, 0xEC};   // nen dialog / rang
inline const QColor kHeaderGreen{0x1F, 0x9A, 0x73};  // thanh tieu de (Garden)
inline const QColor kHeaderOrange{0xE8, 0xA3, 0x17}; // the Water
inline const QColor kHeaderBlue {0x6F, 0xA8, 0xDC};  // the Fertilize
inline const QColor kText      {0x1D, 0x4D, 0x3C};   // chu toi
inline const QColor kTextLight {0xFF, 0xFF, 0xFF};
inline const QColor kTrough    {0xF4, 0xFF, 0xF9};   // nen thanh chi so

inline const QColor kBarHealth {0xFF, 0x6B, 0x8B};   // hong
inline const QColor kBarWater  {0x4D, 0xA3, 0xE8};   // xanh duong
inline const QColor kBarNutrient{0xF2, 0xB8, 0x2E};  // vang

// ---- Font ----
// Nap font pixel neu co assets/fonts/*.ttf (vd Pixelify Sans / Silkscreen / Press Start 2P).
// Khong co file thi dung font he thong dam, tat khu rang cua de nhin gon.
void loadFonts();
QFont font(int pixelSize, bool bold = true);

// ---- Icon 12x12 ve bang code (xem PixelIcons.cpp) ----
// Ten: heart drop leaf coin bag shop brush gear sun can sack bug sprout
QPixmap icon(const QString& name, int scale);

// ---- Ve ----
// Khung pixel co goc cat va mep toi phia duoi. Tra ve vung ben trong (de ve noi dung).
QRect drawPanel(QPainter& p, const QRect& r, const QColor& fill = kPanelFill);

// Khung co thanh tieu de mau (nhu "Training" trong anh mau). Tra ve vung noi dung ben duoi tieu de.
QRect drawHeaderPanel(QPainter& p, const QRect& r, const QString& title,
                      const QColor& headerColor, const QString& iconName = {},
                      int headerHeight = 34, const QColor& bodyFill = kPanelFill);

// Thanh chi so chia o (segmented), fraction 0..1
void drawSegmentBar(QPainter& p, const QRect& r, double fraction, const QColor& fill, int segments = 10);

// Cat anh ve dang xam nau cho cay heo
QPixmap witheredCopy(const QPixmap& src);

// Nhan nho (chip) co khung pixel, nam NGAY TREN diem bottomCenter; tu dich vao trong `bounds` neu bi tran.
void drawChip(QPainter& p, const QPoint& bottomCenter, const QString& text, const QRect& bounds,
              const QColor& fill = kPanelFill, const QColor& textColor = kText);

constexpr int kHeaderHeight = 34;
constexpr int kBottomShade  = 4;   // do day mep toi duoi panel

} // namespace ui::theme
