#include "OverlayHost.h"
#include <QStackedLayout>

namespace ui {

OverlayHost::OverlayHost(QWidget* base, QWidget* parent) : QWidget(parent), m_base(base) {
    m_layout = new QStackedLayout(this);
    m_layout->setStackingMode(QStackedLayout::StackAll);   // mọi widget cùng kích thước; widget "current" nằm trên cùng
    m_layout->addWidget(base);                             // index 0
}

void OverlayHost::add(QWidget* overlay) {
    m_layout->addWidget(overlay);
    overlay->hide();                                       // StackAll không tự ẩn widget mới thêm
    m_overlays.push_back(overlay);
}

void OverlayHost::openOverlay(QWidget* overlay) {
    overlay->show();
    m_layout->setCurrentWidget(overlay);                   // nằm trên màn chơi
    overlay->setFocus();                                   // để phím Esc hoạt động
}

void OverlayHost::closeOverlay(QWidget* overlay) {
    overlay->hide();
    m_layout->setCurrentWidget(m_base);
}

void OverlayHost::closeAll() {
    for (QWidget* o : m_overlays) o->hide();
    m_layout->setCurrentWidget(m_base);
}

bool OverlayHost::anyOpen() const {
    for (const QWidget* o : m_overlays)
        if (!o->isHidden()) return true;
    return false;
}

} // namespace ui
