#include "MainWindow.h"
#include <QCloseEvent>
#include <QDir>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QStandardPaths>
#include <QVBoxLayout>

QString MainWindow::savePath() {
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + "/save.txt";
}

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Plant Game");
    resize(480, 640);

    m_game.load(savePath().toStdString());

    auto* central = new QWidget;
    auto* layout = new QVBoxLayout(central);

    m_coinLabel = new QLabel;

    m_plantLabel = new QLabel;
    m_plantLabel->setAlignment(Qt::AlignCenter);
    QPixmap pm(":/assets/plant.png");
    m_plantLabel->setPixmap(pm.scaled(200, 200, Qt::KeepAspectRatio,
                                      Qt::FastTransformation)); // giữ nét pixel art

    m_waterBar = new QProgressBar;
    m_waterBar->setRange(0, 100);

    auto* btn = new QPushButton("Water");

    layout->addWidget(m_coinLabel);
    layout->addWidget(m_plantLabel, 1);
    layout->addWidget(m_waterBar);
    layout->addWidget(btn);
    setCentralWidget(central);

    setStyleSheet(R"(
        QMainWindow { background: #d8f0e0; }
        QLabel { font-size: 18px; color: #2e5d46; }
        QPushButton {
            background: #5fb38a; color: white; font-size: 18px;
            border: 2px solid #2e5d46; border-radius: 10px; padding: 10px;
        }
        QPushButton:hover { background: #74c79c; }
        QProgressBar {
            border: 2px solid #2e5d46; border-radius: 8px;
            text-align: center; background: white; height: 22px;
        }
        QProgressBar::chunk { background: #5fb3d9; border-radius: 6px; }
    )");

    connect(btn, &QPushButton::clicked, this, [this] { m_game.waterPlant(); refresh(); });
    connect(&m_timer, &QTimer::timeout, this, [this] { m_game.tick(); refresh(); });
    m_timer.start(1000);

    refresh();
}

void MainWindow::refresh() {
    m_coinLabel->setText(QString("Coins: %1").arg(m_game.coins()));
    m_waterBar->setValue(m_game.water());
}

void MainWindow::closeEvent(QCloseEvent* e) {
    m_game.save(savePath().toStdString());
    e->accept();
}