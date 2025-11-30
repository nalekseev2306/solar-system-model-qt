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
namespace Ui {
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
    int cometCounter = 1;

    QWidget* floatingCometPanel;
    QPushButton* toggleCometPanelButton;
    bool cometPanelVisible;

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    void updateCometCount();

protected:
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void onTimeSpeedChanged(int value);
    void onToggleLabels();
    void onToggleOrbits();
    void onToggleCometPanel();

    void onCreateComet();
    void onCreateRandomComet();
    void onRemoveComet();
    void onRemoveAllComet();

private:
    Ui::MainWindow *ui;
};

#endif // MAINWINDOW_H
