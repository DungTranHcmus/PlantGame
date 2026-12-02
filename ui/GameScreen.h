#pragma once
// Man hinh choi chinh: nen phong vuon pixel-art + HUD phu len tren.
// Chi hien thi va phat tin hieu; logic nam o core/ va MainWindow.
#include <QPixmap>
#include <QWidget>

class QLabel;

namespace pg { class Plant; }

namespace ui {

class PlantView;
class StatBar;
class PixelButton;

class GameScreen : public QWidget {
    Q_OBJECT
public:
    explicit GameScreen(QWidget* parent = nullptr);

    PlantView* plantView() const { return m_plantView; }

    // ---- Cap nhat hien thi ----
    void setPlayer(const QString& name, int level, int xp, int xpNext);
    void setCoins(int coins);
    void setClock(const QString& hhmm, bool daytime);
    void setSpeed(int multiplier);                    // chu tren nut "Speed xN"
    void updateFromPlant(const pg::Plant* plant);     // thanh chi so, goi y, bat/tat nut

signals:
    void waterClicked();
    void fertilizeClicked();
    void harvestClicked();
    void plantSeedClicked();
    void shopClicked();
    void bagClicked();
    void decorateClicked();
    void settingsClicked();
    void speedClicked();

protected:
    void paintEvent(QPaintEvent*) override;
    void resizeEvent(QResizeEvent*) override;

private:
    void buildHud();
    void setTip(const QString& text);

    QPixmap m_bgScaled;     // nen da phong to theo kich thuoc cua so
    PlantView* m_plantView = nullptr;

    StatBar *m_health = nullptr, *m_water = nullptr, *m_nutrient = nullptr;
    QLabel *m_nameLabel = nullptr, *m_levelLabel = nullptr, *m_xpLabel = nullptr;
    QLabel *m_timeTitle = nullptr, *m_timeValue = nullptr;
    QLabel *m_coinValue = nullptr, *m_tipLabel = nullptr;
    PixelButton *m_waterBtn = nullptr, *m_fertBtn = nullptr, *m_harvestBtn = nullptr,
                *m_plantBtn = nullptr, *m_speedBtn = nullptr;
};

} // namespace ui
