#pragma once
// Ve cay (sprite 32x32 phong to nguyen so lan) + chau + sau. Chi hien thi, khong sua Plant.
#include <QHash>
#include <QPixmap>
#include <QWidget>

namespace pg { class Plant; }

namespace ui {

class PlantView : public QWidget {
    Q_OBJECT
public:
    explicit PlantView(QWidget* parent = nullptr);

    void setPlant(const pg::Plant* plant);   // nullptr = slot trong

    QSize minimumSizeHint() const override { return {240, 260}; }

signals:
    void pestClicked(int index);   // bam trung 1 con sau
    void plantClicked();           // bam vao cay (dung de thu hoach khi chin)

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override;

private:
    struct Layout { QRect sprite; int scale; };
    Layout layoutNow() const;
    QPixmap spriteFor(const pg::Plant& p);
    int pestIconScale(int spriteScale) const { return qMax(2, spriteScale / 3); }

    const pg::Plant* m_plant = nullptr;
    QHash<QString, QPixmap> m_cache;
};

} // namespace ui
