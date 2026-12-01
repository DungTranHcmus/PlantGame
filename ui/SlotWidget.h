#pragma once
#include <QWidget>
#include "core/Garden.h"

// Một ô vườn: tự vẽ chậu + sprite cây + sâu. Chỉ HIỂN THỊ và phát tín hiệu,
// mọi quyết định (tưới, mua slot, gỡ sâu...) do MainWindow xử lý qua core/.
class SlotWidget : public QWidget {
    Q_OBJECT
public:
    SlotWidget(const pg::Garden* garden, int index, QWidget* parent = nullptr);

    void setSelected(bool selected);
    QSize sizeHint() const override { return {170, 230}; }

signals:
    void clicked(int slotIndex);
    void pestClicked(int slotIndex, int pestIndex);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    enum class State { Locked, NextToUnlock, Empty, Planted };
    State state() const;
    const pg::Plant* plant() const;
    QRect spriteRect() const;
    QRect potRect() const;

    const pg::Garden* m_garden;
    int  m_index;
    bool m_selected = false;
};
