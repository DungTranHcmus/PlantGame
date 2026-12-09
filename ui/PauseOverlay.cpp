#include "PauseOverlay.h"
#include "PixelTheme.h"
#include "PixelWidgets.h"
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QSlider>
#include <QVBoxLayout>

namespace ui {
using namespace theme;

namespace {

QLabel* label(const QString& text, int px, const QColor& color, Qt::Alignment al = Qt::AlignCenter) {
    auto* l = new QLabel(text);
    l->setFont(theme::font(px, true));
    l->setAlignment(al);
    l->setStyleSheet(QStringLiteral("color:%1;background:transparent;").arg(color.name()));
    return l;
}

// Trang chung: ten game + tieu de (giong the Log in)
QVBoxLayout* pageSkeleton(QWidget* page, const QString& title) {
    auto* v = new QVBoxLayout(page);
    v->setContentsMargins(6, 4, 6, 4);
    v->setSpacing(10);
    v->addWidget(label(QStringLiteral("Virtual Garden Simulator"), 15, kOutline));
    v->addWidget(label(title, 24, kText));
    return v;
}

PixelButton* button(const QString& text, PixelButton::Style style) {
    auto* b = new PixelButton(text, style);
    b->setFixedHeight(42);
    return b;
}

// Thanh truot kieu pixel: rãnh trắng viền xanh, phần đã kéo tô xanh, núm vuông
const char* kSliderQss =
    "QSlider{min-height:30px;}"
    "QSlider::groove:horizontal{height:14px;background:#F4FFF9;border:3px solid #1F6F55;}"
    "QSlider::sub-page:horizontal{background:#1F9A73;}"
    "QSlider::handle:horizontal{width:14px;height:24px;margin:-8px 0;background:#A6E8CC;"
    "border:3px solid #1F6F55;}"
    "QSlider::handle:horizontal:hover{background:#D6F8E8;}";

} // namespace

PauseOverlay::PauseOverlay(QWidget* parent) : QWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);

    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);

    auto* card = new PixelPanel;
    card->setFill(kPanelPale);
    card->setFixedWidth(380);

    card->body()->addWidget(buildMainPage());

    outer->addWidget(card, 0, Qt::AlignCenter);
}

QWidget* PauseOverlay::volumeRow(const QString& name, int initial, QSlider*& slider) {
    auto* row = new QWidget;
    auto* v = new QVBoxLayout(row);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(2);

    auto* top = new QHBoxLayout;
    auto* nameLabel = label(name, 13, kText, Qt::AlignLeft | Qt::AlignVCenter);
    auto* valueLabel = label(QStringLiteral("%1%").arg(initial), 13, kText.lighter(130),
                             Qt::AlignRight | Qt::AlignVCenter);
    top->addWidget(nameLabel);
    top->addWidget(valueLabel);
    v->addLayout(top);

    slider = new QSlider(Qt::Horizontal);
    slider->setRange(0, 100);
    slider->setSingleStep(5);
    slider->setPageStep(10);
    slider->setValue(initial);
    slider->setStyleSheet(QString::fromLatin1(kSliderQss));
    slider->setCursor(Qt::PointingHandCursor);
    connect(slider, &QSlider::valueChanged, valueLabel,
            [valueLabel](int val) { valueLabel->setText(QStringLiteral("%1%").arg(val)); });
    v->addWidget(slider);
    return row;
}

QWidget* PauseOverlay::buildMainPage() {
    auto* page = new QWidget;
    auto* v = pageSkeleton(page, QStringLiteral("Paused"));
    v->addSpacing(2);

    auto* resume = button(QStringLiteral("Resume"), PixelButton::Style::Primary);
    v->addWidget(resume);

    v->addWidget(volumeRow(QStringLiteral("Music"), 70, m_music));
    v->addWidget(volumeRow(QStringLiteral("Sound"), 80, m_sound));

    auto* logout = button(QStringLiteral("Log out"), PixelButton::Style::Secondary);
    auto* exitBtn = button(QStringLiteral("Exit"), PixelButton::Style::Secondary);
    v->addWidget(logout);
    v->addWidget(exitBtn);

    connect(resume,   &QAbstractButton::clicked, this, &PauseOverlay::resumeRequested);
    connect(logout,   &QAbstractButton::clicked, this, &PauseOverlay::logoutRequested);
    connect(exitBtn,  &QAbstractButton::clicked, this, &PauseOverlay::exitRequested);
    connect(m_music, &QSlider::valueChanged, this, &PauseOverlay::musicVolumeChanged);
    connect(m_sound, &QSlider::valueChanged, this, &PauseOverlay::soundVolumeChanged);
    return page;
}

int PauseOverlay::musicVolume() const { return m_music->value(); }
int PauseOverlay::soundVolume() const { return m_sound->value(); }

void PauseOverlay::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), QColor(0, 0, 0, 105));   // lam toi man hinh phia sau
}

void PauseOverlay::keyPressEvent(QKeyEvent* e) {
    if (e->key() == Qt::Key_Escape) {
        emit resumeRequested();                                          // Esc = tiep tuc
    } else {
        QWidget::keyPressEvent(e);
    }
}

} // namespace ui
