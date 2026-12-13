#pragma once
// Chụp ảnh cây: lấy khung cảnh (nền + chậu + cây, KHÔNG có HUD/nút bấm) rồi cho người chơi lưu thành file ảnh.
// Chỉ lo phần ảnh/file; luật chơi (có cây mới chụp được...) do MainWindow quyết định.
#include <QPixmap>
#include <QString>

class QWidget;

namespace ui::photo {

enum class SaveResult { Saved, Cancelled, Failed };

// Vẽ riêng widget cảnh chơi (GameView), bỏ các widget con (thẻ HUD, nút...). Ảnh theo độ phân giải thật của màn hình.
QPixmap grabScene(QWidget* view);

// Chớp trắng ngắn phủ lên `over` (~0.25s) báo hiệu đã chụp. Tự xoá khi xong.
void flash(QWidget* over);

// Tên file gợi ý, ví dụ "Radish_20261212_153045.png"
QString suggestedFileName(const QString& plantName);

// Hộp thoại "Save photo": mở sẵn ở thư mục Pictures, chọn PNG hoặc JPG. savedPath chỉ có giá trị khi Saved.
SaveResult askAndSave(QWidget* parent, const QPixmap& photo, const QString& plantName, QString* savedPath);

} // namespace ui::photo
