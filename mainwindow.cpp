#include "mainwindow.h"
#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent):
    QMainWindow(parent), ui(new Ui::MainWindow)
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
    timeSpeedSlider->setRange(1, 9901);
    timeSpeedSlider->setValue(1);

    // resetViewButton = new QPushButton("Сброс вида", this);

    controlLayout->addWidget(new QLabel("Скорость:", this));
    controlLayout->addWidget(timeSpeedSlider);
    controlLayout->addWidget(timeSpeedLabel);
    // controlLayout->addWidget(resetViewButton);

    // добавил это
    QHBoxLayout* cometControlLayout = new QHBoxLayout();
    cometComboBox = new QComboBox(this);
    // cometComboBox->addItem("Halley");
    // cometComboBox->addItem("Hale-Bopp");
    // cometComboBox->addItem("Hyperbolic");
    // cometComboBox->addItem("Parabolic");
    cometComboBox->addItem("Энке");
    addCometButton = new QPushButton("Добавить комету", this);
    removeCometButton = new QPushButton("Удалить комету", this);
    cometControlLayout->addWidget(new QLabel("Кометы:", this));
    cometControlLayout->addWidget(cometComboBox);
    cometControlLayout->addWidget(addCometButton);
    cometControlLayout->addWidget(removeCometButton);

    mainLayout->addLayout(controlLayout);
    mainLayout->addLayout(cometControlLayout); // добавил это
    mainLayout->addWidget(solarSystemView);
    setCentralWidget(centralWidget);

    setWindowTitle("Солнечная система");
    resize(1600, 900);

    connect(timeSpeedSlider, &QSlider::valueChanged, this, &MainWindow::onTimeSpeedChanged);
    // connect(resetViewButton, &QPushButton::clicked, this, &MainWindow::onResetView);

    // добавил это
    connect(addCometButton, &QPushButton::clicked, this, &MainWindow::onAddComet);
    connect(removeCometButton, &QPushButton::clicked, this, &MainWindow::onRemoveComet);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::onTimeSpeedChanged(int value)
{
    double speed = value / 100.0;
    solarSystemView->setTimeSpeed(speed);
    timeSpeedLabel->setText(QString("Скорость времени: %1x").arg(speed + 0.99));
}

// void MainWindow::onResetView()
// {
//     timeSpeedSlider->setValue(1);
//     solarSystemView->resetTransform();
//     solarSystemView->centerOn(0, 0);
// }

// добавлено всё что ниже
void MainWindow::onAddComet()
{
    QString cometName = cometComboBox->currentText();
    solarSystemView->addComet(cometName.toStdString());
}

void MainWindow::onRemoveComet()
{
    solarSystemView->removeComet();
}
