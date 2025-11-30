#include <QGroupBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <random>
#include "mainwindow.h"
#include "ui_mainwindow.h"


const double AU_TO_METERS = 1.496e11;
const double KM_S_TO_M_S = 1000;
const int MAX_COMETS = 10;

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

    cometCountLabel = new QLabel("Комет: 0/10", floatingCometPanel);
    cometCountLabel->setStyleSheet("font-weight: bold; font-size: 12pt; color: white;");
    floatingLayout->addWidget(cometCountLabel);

    QHBoxLayout* cometLayout = new QHBoxLayout();
    QFormLayout* formLayout = new QFormLayout();

    cometNameEdit = new QLineEdit(floatingCometPanel);
    cometNameEdit->setPlaceholderText("Автоимя");
    formLayout->addRow("Имя:", cometNameEdit);

    posXSpinBox = new QDoubleSpinBox(floatingCometPanel);
    posXSpinBox->setRange(0, 30);
    posXSpinBox->setValue(2.0);
    posXSpinBox->setDecimals(2);
    posXSpinBox->setSingleStep(0.1);
    posXSpinBox->setSuffix(" а.е.");
    formLayout->addRow("Позиция X:", posXSpinBox);

    posYSpinBox = new QDoubleSpinBox(floatingCometPanel);
    posYSpinBox->setRange(-30, 0);
    posYSpinBox->setValue(0);
    posYSpinBox->setDecimals(2);
    posYSpinBox->setSingleStep(0.1);
    posYSpinBox->setSuffix(" а.е.");
    formLayout->addRow("Позиция Y:", posYSpinBox);

    velXSpinBox = new QDoubleSpinBox(floatingCometPanel);
    velXSpinBox->setRange(0, 70);
    velXSpinBox->setValue(0);
    velXSpinBox->setDecimals(1);
    velXSpinBox->setSingleStep(1);
    velXSpinBox->setSuffix(" км/с");
    formLayout->addRow("Скорость X:", velXSpinBox);

    velYSpinBox = new QDoubleSpinBox(floatingCometPanel);
    velYSpinBox->setRange(0, 70);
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
    removeAllCometButton = new QPushButton("Удалить все", floatingCometPanel);
    buttonLayout->addWidget(createCometButton);
    buttonLayout->addWidget(randomCometButton);
    buttonLayout->addWidget(removeCometButton);
    buttonLayout->addWidget(removeAllCometButton);

    cometLayout->addLayout(buttonLayout);
    floatingLayout->addLayout(cometLayout);

    floatingCometPanel->setFixedSize(400, 250);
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
    connect(removeAllCometButton, &QPushButton::clicked, this, &MainWindow::onRemoveAllComet);

    connect(solarSystemView, &SolarSystemView::cometCountChanged, this, &MainWindow::updateCometCount);
}

double toMeters(double au) { return au * AU_TO_METERS; }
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

void MainWindow::updateCometCount()
{
    int currentCount = solarSystem->getComets().size();
    QString countText = QString("Комет: %1/%2").arg(currentCount).arg(MAX_COMETS);
    cometCountLabel->setText(countText);
}

void MainWindow::onCreateComet()
{   
    if (solarSystem->getComets().size() >= MAX_COMETS)
    {
        QMessageBox::warning(this,
             "Превышено количество комет",
             QString("Достигнуто максимальное количество комет: %1\n\n"
                     "Удалите некоторые кометы перед созданием новых.")
                 .arg(MAX_COMETS));
        return;
    }

    double posX = posXSpinBox->value();
    double posY = posYSpinBox->value();
    double distance = sqrt(posX * posX + posY * posY);

    if (abs(distance) < 1)
    {
        QMessageBox::warning(this,
             "Некорректная позиция",
             "Позиция кометы слишком близко к Солнцу.\n"
             "Расстояние должно быть не менее 1 а.е. от центра.");
        return;
    }

    double velX = velXSpinBox->value();
    double velY = velYSpinBox->value();
    double speed = sqrt(velX * velX + velY * velY);

    if (abs(speed) < 5)
    {
        QMessageBox::warning(this,
             "Некорректная скорость",
             "Скорость кометы слишком мала.\n"
             "Скорость должна быть не менее 5 км/с.");
        return;
    }

    Comet::InitParams params;

    QString name = cometNameEdit->text().trimmed();
    if (name.isEmpty())
    {
        name = QString("Комета %1").arg(cometCounter++);
    }

    params.name = name.toStdString();
    params.position = QVector2D(toMeters(posXSpinBox->value()), toMeters(posYSpinBox->value()));
    params.velocity = QVector2D(toMS(velXSpinBox->value()), toMS(velYSpinBox->value()));

    solarSystemView->addComet(params);
    cometNameEdit->clear();
}

void MainWindow::onCreateRandomComet()
{
    std::random_device rd;
    std::mt19937 gen(rd());

    std::uniform_real_distribution<> posDist(1.0, 30.0);
    std::uniform_real_distribution<> velDist(5.0, 30.0);

    posXSpinBox->setValue(posDist(gen));
    posYSpinBox->setValue(-posDist(gen) * 0.5);
    velXSpinBox->setValue(0);
    velYSpinBox->setValue(velDist(gen));

    cometNameEdit->clear();
    onCreateComet();
}

void MainWindow::onRemoveComet()
{
    solarSystemView->removeComet();
}

void MainWindow::onRemoveAllComet()
{
    solarSystem->clearComets();
    solarSystemView->rebuildScene();
    updateCometCount();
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
