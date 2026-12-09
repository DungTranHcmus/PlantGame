#pragma once
#include <QFrame>
#include <QLabel>
#include <QProgressBar>
#include <QString>
#include <QVBoxLayout>

namespace ui {

struct Card {
    QFrame*      frame;
    QVBoxLayout* body;
};

inline Card makeCard(const QString& title = {}) {
    auto* f = new QFrame;
    f->setObjectName("card");
    auto* body = new QVBoxLayout(f);
    body->setContentsMargins(12, 8, 12, 10);
    body->setSpacing(6);
    if (!title.isEmpty()) {
        auto* t = new QLabel(title);
        t->setObjectName("cardTitle");
        body->addWidget(t);
    }
    return {f, body};
}

inline QProgressBar* makeBar(const QString& name) {
    auto* b = new QProgressBar;
    b->setObjectName(name);
    b->setRange(0, 100);
    b->setFormat("%v%");
    b->setFixedHeight(16);
    return b;
}

} // namespace ui