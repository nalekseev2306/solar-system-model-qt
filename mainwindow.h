#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QComboBox>
#include <QPushButton>
#include <QSlider>
#include <QLabel>
#include <QDoubleSpinBox>
#include "solarsystemview.h"
#include "solarsystem.h"


QT_BEGIN_NAMESPACE
namespace Ui
{
class MainWindow;
}
QT_END_NAMESPACE


class MainWindow : public QMainWindow
{
    Q_OBJECT

private:
    std::shared_ptr<SolarSystem> solarSystem;
    SolarSystemView* solarSystemView;

    QSlider* timeSpeedSlider;
    QLabel* timeSpeedLabel;

    QPushButton* toggleLabelsButton;
    QPushButton* toggleOrbitsButton;
    QPushButton* toggleCometPanelButton;

    QWidget* floatingCometPanel;
    QLabel* cometCountLabel;
    QLineEdit* cometNameEdit;
    QDoubleSpinBox* posXSpinBox;
    QDoubleSpinBox* posYSpinBox;
    QDoubleSpinBox* velXSpinBox;
    QDoubleSpinBox* velYSpinBox;

    QPushButton* createCometButton;
    QPushButton* randomCometButton;
    QPushButton* removeCometButton;
    QPushButton* removeAllCometButton;

    bool cometPanelVisible;
    int cometCounter = 1;

    static constexpr int MAX_COMETS = 10;
    static constexpr int INITIAL_WIDTH = 1600;
    static constexpr int INITIAL_HEIGHT = 900;
    static constexpr int COMET_PANEL_WIDTH = 400;
    static constexpr int COMET_PANEL_HEIGHT = 250;
    static constexpr double MIN_COMET_DISTANCE = 1.0;
    static constexpr double MIN_COMET_SPEED = 5.0;
    static constexpr double AU_TO_METERS = 1.496e11;
    static constexpr double KM_S_TO_M_S = 1000.0;

    static double auToM(double au);
    static double kmsToMs(double kmS);

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    void updateCometCount();

private:
    void initializeSolarSystem();
    void setupMainLayout();
    void setupControlPanel();
    void setupCometPanel();
    void setupConnections();

    Ui::MainWindow *ui;

protected:
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void onTimeSpeedChanged(int value);
    void onToggleLabels();
    void onToggleOrbits();
    void onToggleCometPanel();

    void onCreateComet();
    void onCreateRandomComet();
    void onRemoveLastComet();
    void onRemoveAllComet();

};

#endif // MAINWINDOW_H
