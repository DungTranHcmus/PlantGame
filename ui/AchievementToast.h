#pragma once
// Thong bao noi giua man hinh khi dat thanh tich: "New Achievement Unlock: <ten>" (chu xanh vien trang + tia sang vang).
// Phu len toan bo cua so cha, khong nhan chuot (khong chan thao tac cua nguoi choi).
// Nhieu thanh tich dat cung luc thi xep hang: hien lan luot, cai sau ngan hon.
#include <QElapsedTimer>
#include <QPixmap>
#include <QRectF>
#include <QRect>
#include <QStringList>
#include <QTimer>
#include <QWidget>

namespace ui {

class AchievementToast : public QWidget {
    Q_OBJECT
public:
    explicit AchievementToast(QWidget* host);        // host = widget cha; toast tu co gian theo host

    void push(const QString& achievementName);       // them vao hang cho (hien ngay neu dang ranh)
    void clear();                                    // bo het (dang xuat / doi nguoi choi)
    bool busy() const { return m_active || !m_queue.isEmpty(); }

signals:
    void started(const QString& achievementName);    // moi khi 1 thong bao bat dau hien (MainWindow phat am thanh)

protected:
    void paintEvent(QPaintEvent*) override;
    bool eventFilter(QObject* watched, QEvent* e) override;

private:
    void startNext();
    void rebuildCache(double px, qreal dpr, const QString& key);
    void tick();

    QStringList   m_queue;
    QString       m_current;
    bool          m_active = false;
    int           m_holdMs = 2800;
    QElapsedTimer m_clock;
    QTimer        m_timer;
    QPixmap       m_cache;                           // chu + vien + dong goi y da ve san
    QRectF        m_cacheRect, m_titleRect;          // toa do trong khong gian chu (goc = duong co so dong chinh)
    QRect         m_dirty;                           // vung cua so can ve lai moi khung hinh
    QString       m_cacheKey;
    int           m_gapLeftMs = 0;                   // nghi ngan giua 2 thong bao lien tiep
};

} // namespace ui
