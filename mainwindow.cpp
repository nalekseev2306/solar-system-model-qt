#include <QGroupBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <random>
#include "mainwindow.h"
#include "ui_mainwindow.h"


const double AU_TO_METERS = 1.496e11;
const double EARTH_MASS_TO_KG = 5.972e24;
const double EARTH_RADIUS_TO_M = 6.371e6;
const double KM_S_TO_M_S = 1000;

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
    toggleLabelsButton->setMinimumWidth(100);
    toggleOrbitsButton = new QPushButton("Орбиты: ВКЛ", this);
    toggleOrbitsButton->setMinimumWidth(100);
    toggleCometPanelButton = new QPushButton("▶ Кометы", this);
    toggleCometPanelButton->setMinimumWidth(100);

    controlLayout->addWidget(toggleCometPanelButton);
    controlLayout->addWidget(toggleLabelsButton);
    controlLayout->addWidget(toggleOrbitsButton);
    controlLayout->addWidget(new QLabel("Скорость:", this));
    controlLayout->addWidget(timeSpeedSlider);
    controlLayout->addWidget(timeSpeedLabel);

    mainLayout->addLayout(controlLayout);
    mainLayout->addWidget(solarSystemView);
    setCentralWidget(centralWidget);

    floatingCometPanel = new QWidget(solarSystemView);
    floatingCometPanel->setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);
    floatingCometPanel->setStyleSheet(
        "QWidget {"
        "    background-color: rgba(50, 50, 50, 220);"
        "    border: 2px solid #666;"
        "    border-radius: 8px;"
        "    padding: 5px;"
        "}"
        "QLabel { color: white; }"
        "QPushButton {"
        "    background-color: #5A5A5A;"
        "    color: white;"
        "    border: 1px solid #777;"
        "    border-radius: 4px;"
        "    padding: 5px;"
        "}"
        "QPushButton:hover {"
        "    background-color: #6A6A6A;"
        "}"
        "QLineEdit, QDoubleSpinBox {"
        "    background-color: rgba(50, 50, 50, 220);"
        "    border: 1px solid #777;"
        "    border-radius: 3px;"
        "    padding: 2px;"
        "}"
        );

    QVBoxLayout* floatingLayout = new QVBoxLayout(floatingCometPanel);

    QLabel* panelTitle = new QLabel("Создание комет", floatingCometPanel);
    panelTitle->setStyleSheet("font-weight: bold; font-size: 12pt; color: white;");
    floatingLayout->addWidget(panelTitle);

    QHBoxLayout* cometLayout = new QHBoxLayout();
    QFormLayout* formLayout = new QFormLayout();

    cometNameEdit = new QLineEdit(floatingCometPanel);
    cometNameEdit->setPlaceholderText("Автоимя");
    formLayout->addRow("Имя:", cometNameEdit);

    massSpinBox = new QDoubleSpinBox(floatingCometPanel);
    massSpinBox->setRange(1e-8, 1e-3);
    massSpinBox->setValue(5e-5);
    massSpinBox->setDecimals(8);
    massSpinBox->setSingleStep(5e-7);
    massSpinBox->setSuffix(" массы Земли");
    formLayout->addRow("Масса:", massSpinBox);

    radiusSpinBox = new QDoubleSpinBox(floatingCometPanel);
    radiusSpinBox->setRange(1e-5, 1e-2);
    radiusSpinBox->setValue(5e-4);
    radiusSpinBox->setDecimals(5);
    radiusSpinBox->setSingleStep(1e-4);
    radiusSpinBox->setSuffix(" радиуса Земли");
    formLayout->addRow("Радиус:", radiusSpinBox);

    posXSpinBox = new QDoubleSpinBox(floatingCometPanel);
    posXSpinBox->setRange(-50, 50);
    posXSpinBox->setValue(2.0);
    posXSpinBox->setDecimals(2);
    posXSpinBox->setSingleStep(0.1);
    posXSpinBox->setSuffix(" а.е.");
    formLayout->addRow("Позиция X:", posXSpinBox);

    posYSpinBox = new QDoubleSpinBox(floatingCometPanel);
    posYSpinBox->setRange(-50, 50);
    posYSpinBox->setValue(0);
    posYSpinBox->setDecimals(2);
    posYSpinBox->setSingleStep(0.1);
    posYSpinBox->setSuffix(" а.е.");
    formLayout->addRow("Позиция Y:", posYSpinBox);

    velXSpinBox = new QDoubleSpinBox(floatingCometPanel);
    velXSpinBox->setRange(-100, 100);
    velXSpinBox->setValue(0);
    velXSpinBox->setDecimals(1);
    velXSpinBox->setSingleStep(1);
    velXSpinBox->setSuffix(" км/с");
    formLayout->addRow("Скорость X:", velXSpinBox);

    velYSpinBox = new QDoubleSpinBox(floatingCometPanel);
    velYSpinBox->setRange(-100, 100);
    velYSpinBox->setValue(20);
    velYSpinBox->setDecimals(1);
    velYSpinBox->setSingleStep(1);
    velYSpinBox->setSuffix(" км/с");
    formLayout->addRow("Скорость Y:", velYSpinBox);

    cometLayout->addLayout(formLayout);

    QVBoxLayout* buttonLayout = new QVBoxLayout();
    createCometButton = new QPushButton("Создать комету", floatingCometPanel);
    randomCometButton = new QPushButton("Случайная комета", floatingCometPanel);
    removeCometButton = new QPushButton("Удалить комету", floatingCometPanel);
    buttonLayout->addWidget(createCometButton);
    buttonLayout->addWidget(randomCometButton);
    buttonLayout->addWidget(removeCometButton);

    cometLayout->addLayout(buttonLayout);
    floatingLayout->addLayout(cometLayout);

    floatingCometPanel->setFixedSize(500, 300);
    floatingCometPanel->move(25, 70);
    cometPanelVisible = false;

    setWindowTitle("Солнечная система");
    resize(1600, 900);

    connect(timeSpeedSlider, &QSlider::valueChanged, this, &MainWindow::onTimeSpeedChanged);
    connect(toggleLabelsButton, &QPushButton::clicked, this, &MainWindow::onToggleLabels);
    connect(toggleOrbitsButton, &QPushButton::clicked, this, &MainWindow::onToggleOrbits);
    connect(toggleCometPanelButton, &QPushButton::clicked, this, &MainWindow::onToggleCometPanel);
    connect(createCometButton, &QPushButton::clicked, this, &MainWindow::onCreateComet);
    connect(randomCometButton, &QPushButton::clicked, this, &MainWindow::onCreateRandomComet);
    connect(removeCometButton, &QPushButton::clicked, this, &MainWindow::onRemoveComet);
}

double toMeters(double au) { return au * AU_TO_METERS; }
double toKg(double earthMasses) { return earthMasses * EARTH_MASS_TO_KG; }
double toM(double earthRadii) { return earthRadii * EARTH_RADIUS_TO_M; }
double toMS(double kmS) { return kmS * KM_S_TO_M_S; }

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

void MainWindow::onCreateComet()
{   
    const int MAX_COMETS = 10;

    if (solarSystem->getComets().size() >= MAX_COMETS)
    {
        QMessageBox::warning(this,
             "Превышено количество комет",
             QString("Достигнуто максимальное количество комет: %1\n\n"
                     "Удалите некоторые кометы перед созданием новых.")
                 .arg(MAX_COMETS));
        return;
    }

    Comet::InitParams params;

    QString name = cometNameEdit->text().trimmed();
    if (name.isEmpty())
    {
        name = QString("Комета %1").arg(cometCounter++);
    }

    params.name = name.toStdString();
    params.mass = toKg(massSpinBox->value());
    params.radius = toM(radiusSpinBox->value());
    params.position = QVector2D(toMeters(posXSpinBox->value()), toMeters(posYSpinBox->value()));
    params.velocity = QVector2D(toMS(velXSpinBox->value()), toMS(velYSpinBox->value()));

    solarSystemView->addComet(params);
    cometNameEdit->clear();
}

void MainWindow::onCreateRandomComet()
{
    std::random_device rd;
    std::mt19937 gen(rd());

    std::uniform_real_distribution<> posDist(1.0, 10.0);
    std::uniform_real_distribution<> velDist(10.0, 40.0);
    std::uniform_real_distribution<> massDist(1e-8, 1e-5);
    std::uniform_real_distribution<> radiusDist(1e-5, 2e-3);

    posXSpinBox->setValue(posDist(gen));
    posYSpinBox->setValue(0);
    velXSpinBox->setValue(0);
    velYSpinBox->setValue(velDist(gen));
    massSpinBox->setValue(massDist(gen));
    radiusSpinBox->setValue(radiusDist(gen));

    cometNameEdit->clear();
    onCreateComet();
}

void MainWindow::onRemoveComet()
{
    solarSystemView->removeComet();
}

void MainWindow::onToggleCometPanel()
{
    cometPanelVisible = !cometPanelVisible;
    floatingCometPanel->setVisible(cometPanelVisible);

    if (cometPanelVisible)
    {
        QPoint viewPos = solarSystemView->mapToGlobal(QPoint(0, 0));

        int x = viewPos.x() + 2;
        int y = viewPos.y() + 5;

        toggleCometPanelButton->setText("▼ Кометы");
        floatingCometPanel->move(x, y);
    }
    else
    {
        toggleCometPanelButton->setText("▶ Кометы");
    }
}

void MainWindow::resizeEvent(QResizeEvent* event)
{
    QMainWindow::resizeEvent(event);
    if (cometPanelVisible)
    {
        QPoint viewPos = solarSystemView->mapToGlobal(QPoint(0, 0));

        int x = viewPos.x() + 2;
        int y = viewPos.y() + 5;

        floatingCometPanel->move(x, y);
    }
}
