#pragma once
// Ba widget "pixel" dung lai o moi man hinh:
//   PixelPanel  - khung (tuy chon co thanh tieu de), chua layout ben trong
//   StatBar     - icon + nhan + thanh chia o + "gia tri / toi da"
//   PixelButton - nut tu ve, nhieu kieu (Primary, Secondary, Card, Icon, Row)
#include <QAbstractButton>
#include <QColor>
#include <QPixmap>
#include <QWidget>

class QVBoxLayout;
class QEnterEvent;

namespace ui {

class PixelPanel : public QWidget {
    Q_OBJECT
public:
    explicit PixelPanel(QWidget* parent = nullptr);

    void setHeader(const QString& title, const QColor& color, const QString& iconName = {});
    void setFill(const QColor& c);
    // Layout de them widget con vao; le da chua san cho vien / tieu de / mep toi.
    QVBoxLayout* body() const { return m_body; }

protected:
    void paintEvent(QPaintEvent*) override;

private:
    void updateMargins();

    QVBoxLayout* m_body;
    QString m_title;
    QColor  m_headerColor;
    QString m_icon;
    QColor  m_fill;
    bool    m_hasHeader = false;
};

class StatBar : public QWidget {
    Q_OBJECT
public:
    StatBar(const QString& label, const QString& iconName, const QColor& barColor,
            bool framed = true, QWidget* parent = nullptr);

    void setValue(double value, double maxValue = 100.0);
    double value() const { return m_value; }
    QSize sizeHint() const override { return {300, 74}; }
    QSize minimumSizeHint() const override { return {200, 74}; }

protected:
    void paintEvent(QPaintEvent*) override;

private:
    QString m_label, m_icon;
    QColor  m_color;
    bool    m_framed;
    double  m_value = 0, m_max = 100;
};

class PixelButton : public QAbstractButton {
    Q_OBJECT
public:
    enum class Style {
        Primary,    // xanh dam, chu trang (nut "Log in")
        Secondary,  // xanh nhat, chu toi (nut "Sign up")
        Card,       // the lon co thanh tieu de mau + icon lon (Water / Fertilize)
        Icon,       // o vuong chi co icon (Shop / Bag / ...)
        Row         // dong menu trong panel (Harvest / Plant seed)
    };

    explicit PixelButton(Style style, QWidget* parent = nullptr);
    PixelButton(const QString& text, Style style, QWidget* parent = nullptr);

    void setIconName(const QString& name);          // icon ve bang code
    void setPixmap(const QPixmap& pm);              // hoac anh bat ky (sprite cay)
    void setHeaderColor(const QColor& c) { m_headerColor = c; update(); }

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent*) override;
    void enterEvent(QEnterEvent* e) override;
    void leaveEvent(QEvent* e) override;

private:
    void init();

    Style   m_style;
    QString m_iconName;
    QPixmap m_pixmap;
    QColor  m_headerColor;
    bool    m_hover = false;
};

} // namespace ui
