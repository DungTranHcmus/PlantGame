#pragma once
// Lop phu "Bag": xem do da mua (hat, phan bon, skin chau, nen) va dung ngay.
// Chi lo giao dien; hanh dong that (gieo, bon, trang bi) do MainWindow goi core/.
#include <QWidget>
#include <string>

class QButtonGroup;
class QLabel;
class QScrollArea;

namespace pg { class Player; class Shop; }

namespace ui {

class BagOverlay : public QWidget {
    Q_OBJECT
public:
    BagOverlay(pg::Player& player, const pg::Shop& shop, QWidget* parent = nullptr);

    void open(int selectedSlot);          // dat lai tab, cap nhat noi dung; goi truoc show()

signals:
    void closeRequested();
    void plantSeedRequested(const QString& speciesId);      // gieo vao o dang chon
    void useFertilizerRequested();                          // bon cho cay dang chon
    void equipPotRequested(const QString& potId);
    void equipBackgroundRequested(const QString& bgId);

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;

private:
    void buildUi();
    void setTab(int tab);
    void rebuild(bool keepScroll = true);
    void setFooter(const QString& text, bool good);

    pg::Player&     m_player;
    const pg::Shop& m_shop;

    int m_tab  = 0;     // 0 Seeds, 1 Fertilizer, 2 Pot skins, 3 Backgrounds
    int m_slot = 0;     // o vuon dang chon

    QButtonGroup* m_tabGroup = nullptr;
    QLabel*       m_footer   = nullptr;
    QScrollArea*  m_scroll   = nullptr;
};

} // namespace ui
