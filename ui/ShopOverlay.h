#pragma once
// Lop phu "Shop" phu len man hinh choi: 4 tab (Seeds / Fertilizer / Pots / Backgrounds).
// Chi lo giao dien; viec mua ban do pg::Shop::buy() (core) quyet dinh.
#include <QWidget>
#include <string>

class QButtonGroup;
class QLabel;
class QScrollArea;

namespace pg { class Item; class Player; class Shop; }

namespace ui {

class ShopOverlay : public QWidget {
    Q_OBJECT
public:
    // player: tham chieu toi nguoi choi cua MainWindow (doi tuong khong bi tao lai khi dang nhap)
    ShopOverlay(pg::Player& player, const pg::Shop& shop, QWidget* parent = nullptr);

    void open(int selectedSlot);          // dat lai tab, cap nhat noi dung; goi truoc show()

signals:
    void closeRequested();
    void purchased();                     // coins / tui do thay doi -> MainWindow refresh HUD
    void equipPotRequested(const QString& potId);           // ap dung cho o dang chon
    void equipBackgroundRequested(const QString& bgId);

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;

private:
    void buildUi();
    void setTab(int tab);
    void rebuild(bool keepScroll = true);
    QWidget* makeRow(const pg::Item& item);
    void buy(const std::string& itemId);
    void setFooter(const QString& text, bool good);

    pg::Player&     m_player;
    const pg::Shop& m_shop;

    int m_tab  = 0;     // 0 Seeds, 1 Fertilizer, 2 Pots, 3 Backgrounds
    int m_qty  = 1;     // so luong mua mot lan (hat / phan bon)
    int m_slot = 0;     // o vuon dang chon (de gan skin chau)

    QButtonGroup* m_tabGroup = nullptr;
    QButtonGroup* m_qtyGroup = nullptr;
    QWidget*      m_qtyBox   = nullptr;
    QLabel*       m_coins    = nullptr;
    QLabel*       m_footer   = nullptr;
    QScrollArea*  m_scroll   = nullptr;
};

} // namespace ui
