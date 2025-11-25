#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QComboBox>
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

    // QPushButton* resetViewButton;
    // кнопка отключения орбит
    // кнопка отключения лейблов
    QComboBox* cometComboBox;
    QPushButton* addCometButton;
    QPushButton* removeCometButton;

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onTimeSpeedChanged(int value);
    // void onResetView();
    void onAddComet();
    void onRemoveComet();

private:
    Ui::MainWindow *ui;
};

#endif // MAINWINDOW_H
