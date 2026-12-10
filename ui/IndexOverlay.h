#pragma once
// Man "Index" (album suu tam cay), mo khi bam nut Index o the cong cu. Cung kieu voi Quests / Shop / Bag:
// nen toi + khung giua man hinh. Trang 1: luoi tat ca loai cay (bong den = chua trong, mo = da trong,
// day mau = da thu hoach). Bam vao mot o (da trong/da thu hoach) -> trang chi tiet co hoat anh cay lon len.
// Chi lo giao dien: du lieu doc tu pg::Collection (core/Collection.h), khong sua gi trong core.
#include <QWidget>
#include <vector>
#include "core/Collection.h"

class QLabel;
class QStackedWidget;
class QTimer;

namespace ui {

class PixelPanel;
class PixelButton;
class IndexCard;
class IndexProgress;

class IndexOverlay : public QWidget {
    Q_OBJECT
public:
    explicit IndexOverlay(QWidget* parent = nullptr);

    void open();                                       // ve trang luoi (goi truoc khi show)
    void setCollection(const pg::Collection& data);    // goi khi mo va moi giay khi dang mo

signals:
    void closeRequested();

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override;     // bam ra ngoai khung = dong
    void keyPressEvent(QKeyEvent* e) override;         // Esc = dong (dang xem chi tiet thi quay lai luoi)
    void hideEvent(QHideEvent* e) override;            // dung hoat anh khi an

private:
    void showGrid();
    void showDetail(int index);
    void refreshDetail();                              // cap nhat chu (so lan trong / thu hoach) khong doi khung hinh
    void advancePreview();                             // sang khung hinh ke tiep trong hoat anh

    PixelPanel*     m_panel = nullptr;
    QStackedWidget* m_pages = nullptr;                 // 0 = luoi, 1 = chi tiet
    IndexProgress*  m_progress = nullptr;
    QLabel*         m_summary = nullptr;
    std::vector<IndexCard*> m_cards;                   // cung thu tu voi pg::speciesCatalog()

    QLabel*      m_detailName = nullptr;
    QLabel*      m_preview = nullptr;
    QLabel*      m_stage = nullptr;
    QLabel*      m_detailInfo = nullptr;
    PixelButton* m_back = nullptr;
    QTimer*      m_timer = nullptr;

    pg::Collection m_data;
    int m_detailIndex = -1;                            // -1 = dang o trang luoi
    int m_previewFrame = 0;
};

} // namespace ui
