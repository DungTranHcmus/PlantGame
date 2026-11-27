#pragma once
#include <QMainWindow>
#include <QTimer>
#include "core/Game.h"

class QLabel;
class QProgressBar;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* e) override;

private:
    void refresh();
    static QString savePath();

    Game m_game;
    QTimer m_timer;
    QLabel* m_coinLabel;
    QLabel* m_plantLabel;
    QProgressBar* m_waterBar;
};