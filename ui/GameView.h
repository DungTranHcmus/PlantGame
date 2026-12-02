#pragma once
#include <QPixmap>
#include <QString>
#include <QWidget>

// Widget chính của game: tự vẽ ảnh nền phủ kín cửa sổ.
// Các panel/nút/thanh chỉ số sau này sẽ là widget con đặt lên trên nó.
class GameView : public QWidget {
    Q_OBJECT
public:
    explicit GameView(QWidget* parent = nullptr);

    // Doi anh nen (duong dan Qt resource). Rong / khong doc duoc anh => ve lai anh mac dinh.
    void setBackground(const QString& resPath);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QPixmap m_default;      // :/assets/ui/background.png
    QPixmap m_background;   // anh dang ve
};
