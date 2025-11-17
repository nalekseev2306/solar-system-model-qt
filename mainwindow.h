#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QSlider>
#include <QLabel>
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

    QSlider* sizeScaleSlider;
    QLabel* sizeScaleLabel;

    QSlider* distanceScaleSlider;
    QLabel* distanceScaleLabel;
    QPushButton* resetViewButton;

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onTimeSpeedChanged(int value);
    void onSizeScaleChanged(int value);
    void onDistanceScaleChanged(int value);
    void onResetView();

private:
    Ui::MainWindow *ui;
};

#endif // MAINWINDOW_H
