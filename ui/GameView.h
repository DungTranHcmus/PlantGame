#pragma once
#include <QPixmap>
#include <QWidget>

// Widget chính của game: tự vẽ ảnh nền phủ kín cửa sổ.
// Các panel/nút/thanh chỉ số sau này sẽ là widget con đặt lên trên nó.
class GameView : public QWidget {
    Q_OBJECT
public:
    explicit GameView(QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QPixmap m_background;
};
