#include "mainwindow.h"
#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    solarSystem = std::make_shared<SolarSystem>();
    solarSystem->initialize(true);

    solarSystemView = new SolarSystemView(solarSystem, this);
    solarSystemView->initializeView();

    QWidget* centralWidget = new QWidget(this);
    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);

    QHBoxLayout* controlLayout = new QHBoxLayout();

    timeSpeedLabel = new QLabel("Скорость времени: 1x", this);
    timeSpeedSlider = new QSlider(Qt::Horizontal, this);
    timeSpeedSlider->setRange(1, 1000);
    timeSpeedSlider->setValue(100);

    resetViewButton = new QPushButton("Сброс вида", this);

    controlLayout->addWidget(new QLabel("Скорость:", this));
    controlLayout->addWidget(timeSpeedSlider);
    controlLayout->addWidget(timeSpeedLabel);

    controlLayout->addWidget(resetViewButton);

    mainLayout->addLayout(controlLayout);
    mainLayout->addWidget(solarSystemView);

    setCentralWidget(centralWidget);
    setWindowTitle("Солнечная система");
    resize(1600, 900);

    connect(timeSpeedSlider, &QSlider::valueChanged, this, &MainWindow::onTimeSpeedChanged);
    connect(resetViewButton, &QPushButton::clicked, this, &MainWindow::onResetView);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::onTimeSpeedChanged(int value)
{
    double speed = value / 100.0;
    solarSystemView->setTimeSpeed(speed);
    timeSpeedLabel->setText(QString("Скорость времени: %1x").arg(speed));
}

void MainWindow::onResetView()
{
    timeSpeedSlider->setValue(100);
    solarSystemView->resetTransform();
    solarSystemView->centerOn(0, 0);
}
