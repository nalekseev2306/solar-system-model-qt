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

    toggleLabelsButton = new QPushButton("Лейблы: ВКЛ", this);
    toggleOrbitsButton = new QPushButton("Орбиты: ВКЛ", this);

    controlLayout->addWidget(new QLabel("Скорость:", this));
    controlLayout->addWidget(timeSpeedSlider);
    controlLayout->addWidget(timeSpeedLabel);
    controlLayout->addWidget(toggleLabelsButton);
    controlLayout->addWidget(toggleOrbitsButton);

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
    connect(addCometButton, &QPushButton::clicked, this, &MainWindow::onAddComet);
    connect(removeCometButton, &QPushButton::clicked, this, &MainWindow::onRemoveComet);
    connect(toggleLabelsButton, &QPushButton::clicked, this, &MainWindow::onToggleLabels);
    connect(toggleOrbitsButton, &QPushButton::clicked, this, &MainWindow::onToggleOrbits);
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

void MainWindow::onToggleLabels()
{
    solarSystemView->toggleLabels();
    toggleLabelsButton->setText(
        solarSystemView->areLabelsVisible() ? "Лейблы: ВКЛ": "Лейблы: ВЫКЛ");
}

void MainWindow::onToggleOrbits()
{
    solarSystemView->toggleOrbits();
    toggleOrbitsButton->setText(
        solarSystemView->areOrbitsVisible() ? "Орбиты: ВКЛ": "Орбиты: ВЫКЛ");
}
