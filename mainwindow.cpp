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
    timeSpeedSlider->setRange(1, 10000);
    timeSpeedSlider->setValue(100);

    sizeScaleLabel = new QLabel("Размеры планет: 100%", this);
    sizeScaleSlider = new QSlider(Qt::Horizontal, this);
    sizeScaleSlider->setRange(10, 1000);
    sizeScaleSlider->setValue(100);

    distanceScaleLabel = new QLabel("Масштаб орбит: 100%", this);
    distanceScaleSlider = new QSlider(Qt::Horizontal, this);
    distanceScaleSlider->setRange(10, 500);
    distanceScaleSlider->setValue(100);

    resetViewButton = new QPushButton("Сброс вида", this);

    controlLayout->addWidget(new QLabel("Скорость:", this));
    controlLayout->addWidget(timeSpeedSlider);
    controlLayout->addWidget(timeSpeedLabel);

    controlLayout->addWidget(new QLabel("Размеры:", this));
    controlLayout->addWidget(sizeScaleSlider);
    controlLayout->addWidget(sizeScaleLabel);

    controlLayout->addWidget(new QLabel("Орбиты:", this));
    controlLayout->addWidget(distanceScaleSlider);
    controlLayout->addWidget(distanceScaleLabel);

    controlLayout->addWidget(resetViewButton);

    mainLayout->addLayout(controlLayout);
    mainLayout->addWidget(solarSystemView);

    setCentralWidget(centralWidget);
    setWindowTitle("Солнечная система - Правильные пропорции");
    resize(1600, 900);

    connect(timeSpeedSlider, &QSlider::valueChanged, this, &MainWindow::onTimeSpeedChanged);
    connect(sizeScaleSlider, &QSlider::valueChanged, this, &MainWindow::onSizeScaleChanged);
    connect(distanceScaleSlider, &QSlider::valueChanged, this, &MainWindow::onDistanceScaleChanged);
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

void MainWindow::onSizeScaleChanged(int value)
{
    double scaleMultiplier = value / 100.0;
    solarSystemView->setPlanetSizeScale(scaleMultiplier);
    sizeScaleLabel->setText(QString("Размеры планет: %1%").arg(value));
}

void MainWindow::onDistanceScaleChanged(int value)
{
    double scaleMultiplier = value / 100.0;
    solarSystemView->setOrbitScale(scaleMultiplier);
    distanceScaleLabel->setText(QString("Масштаб орбит: %1%").arg(value));
}

void MainWindow::onResetView()
{
    timeSpeedSlider->setValue(100);
    sizeScaleSlider->setValue(100);
    distanceScaleSlider->setValue(100);
    solarSystemView->resetTransform();
    solarSystemView->centerOn(0, 0);
}
