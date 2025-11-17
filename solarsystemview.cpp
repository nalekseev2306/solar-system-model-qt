#include "solarsystemview.h"
#include <QGraphicsEllipseItem>
#include <QGraphicsSimpleTextItem>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QDebug>
#include <QAbstractScrollArea>


SolarSystemView::SolarSystemView(const std::shared_ptr<SolarSystem> system,
                                 QWidget* parent):
    QGraphicsView(parent), solarSystem(system), currentTime(0), timeSpeed(1.0),
    isDragging(false)
{
    scene = new QGraphicsScene(this);
    setScene(scene);

    setRenderHint(QPainter::Antialiasing);
    setDragMode(QGraphicsView::ScrollHandDrag);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setResizeAnchor(QGraphicsView::AnchorUnderMouse);

    orbitScale = 1.0 / 5e8;
    planetSizeScale = 1;
    satelliteSizeScale = 1;

    animationTimer = new QTimer(this);
    connect(animationTimer, &QTimer::timeout, this, &SolarSystemView::animate);
    animationTimer->start(33);

    scale(0.8, 0.8);
}

SolarSystemView::~SolarSystemView()
{
    animationTimer->stop();
}

void SolarSystemView::initializeView()
{
    scene->clear();
    orbitItems.clear();
    planetItems.clear();
    satelliteItems.clear();
    labelItems.clear();

    double maxOrbitSize = 0;
    auto planets = solarSystem->getPlanets();
    for (const auto& planet : planets) {
        double orbitRadius = planet->getSemiMajorAxis() * orbitScale;
        maxOrbitSize = std::max(maxOrbitSize, orbitRadius);
    }

    scene->setSceneRect(-maxOrbitSize * 1.2, -maxOrbitSize * 1.2,
                        maxOrbitSize * 2.4, maxOrbitSize * 2.4);

    createOrbits();
    createPlanets();
    createSatellites();
    centerOn(0, 0);
}

double SolarSystemView::calculatePlanetDisplaySize(double realRadius)
{
    double earthRadius = 6.371e6;
    double scale = 6 / earthRadius;
    double relativeSize = realRadius * scale * planetSizeScale;

    return relativeSize;
}

double SolarSystemView::calculateSatelliteDisplaySize(double realRadius)
{
    double moonRadius = 1.737e6;
    double scale = 2 / moonRadius;
    double relativeSize = std::fmax(realRadius * scale * satelliteSizeScale, 1.0);

    return relativeSize;
}

void SolarSystemView::createOrbits()
{
    if (!solarSystem) return ;

    auto sun = solarSystem->getSun();
    if (sun)
    {
        double sunDisplaySize = 100;

        auto sunItem = new QGraphicsEllipseItem(-sunDisplaySize / 2, -sunDisplaySize / 2,
                                                sunDisplaySize, sunDisplaySize);
        sunItem->setBrush(QBrush(QColor(255, 255, 0)));
        sunItem->setPen(QPen(QColor(255, 200, 0), 1));
        sunItem->setZValue(100);
        scene->addItem(sunItem);

        // Подпись Солнца
        auto label = new QGraphicsSimpleTextItem("Sun");
        label->setPos(-sunDisplaySize / 2, -sunDisplaySize / 2 - 20);
        label->setBrush(Qt::white);
        label->setZValue(100);
        scene->addItem(label);
    }

    auto planets = solarSystem->getPlanets();
    for (const auto& planet : planets)
    {
        drawOrbit(planet, planet->getColor()); // возможно стоит поменять цвет
    }
}

void SolarSystemView::drawOrbit(const std::shared_ptr<OrbitalObject>& obj,
                                 const QColor& color)
{
    if (!obj) return ;

    double a = obj->getSemiMajorAxis() * orbitScale;
    double e = obj->getEccentricity();
    double b = a * sqrt(1 - e * e);

    QGraphicsEllipseItem* orbitItem = new QGraphicsEllipseItem(-a, -b, 2 * a, 2 * b);

    QPen orbitPen(color);
    orbitPen.setWidth(1);
    orbitPen.setStyle(Qt::DotLine);
    orbitItem->setPen(orbitPen);
    orbitItem->setZValue(-10);

    scene->addItem(orbitItem);
    orbitItems[obj->getName()] = orbitItem;
}

void SolarSystemView::createPlanets()
{
    if (!solarSystem) return ;

    auto planets = solarSystem->getPlanets();

    // Сначала вычисляем все размеры для сохранения пропорций
    QMap<std::string, double> planetSizes;
    for (const auto& planet : planets)
    {
        double displaySize = calculatePlanetDisplaySize(planet->getRadius());
        planetSizes[planet->getName()] = displaySize;
    }

    for (const auto& planet: planets)
    {
        double radius = planetSizes[planet->getName()];

        QGraphicsEllipseItem* planetItem = new QGraphicsEllipseItem(
            -radius / 2, -radius / 2, radius, radius);

        planetItem->setBrush(planet->getColor());
        planetItem->setPen(QPen(planet->getColor(), 0.5));
        planetItem->setZValue(10);

        scene->addItem(planetItem);
        planetItems[planet->getName()] = planetItem;

        // Подпись планеты
        auto label = new QGraphicsSimpleTextItem(QString::fromStdString(planet->getName()));
        label->setBrush(Qt::white);
        label->setZValue(20);
        scene->addItem(label);
        labelItems[planet->getName()] = label;
    }
}

void SolarSystemView::createSatellites()
{
    if (!solarSystem) return;

    auto planets = solarSystem->getPlanets();
    for (const auto& planet : planets)
    {
        auto satellites = planet->getSatellites();

        for (const auto& satellite : satellites)
        {
            double satRadius = calculateSatelliteDisplaySize(satellite->getRadius());

            QGraphicsEllipseItem* satItem = new QGraphicsEllipseItem(
                -satRadius / 2, -satRadius / 2, satRadius, satRadius);
            satItem->setBrush(satellite->getColor());
            satItem->setPen(QPen(satellite->getColor(), 0.3));
            satItem->setZValue(30);

            scene->addItem(satItem);
            satelliteItems[satellite->getName()] = satItem;

            // лейблы для спутников
        }
    }
}

QPointF SolarSystemView::toSceneCoordinates(const QVector2D& position)
{
    return QPointF(position.x() * orbitScale, position.y() * orbitScale);
}

QPointF SolarSystemView::toSatelliteOrbitCoordinates(const QVector2D& relativePosition)
{
    // Увеличиваем масштаб орбит спутников для лучшей видимости
    double satelliteOrbitScale = orbitScale;
    return QPointF(relativePosition.x() * satelliteOrbitScale,
                   relativePosition.y() * satelliteOrbitScale);
}

void SolarSystemView::updatePositions()
{
    auto planets = solarSystem->getPlanets();
    for (const auto& planet : planets)
    {
        planet->updatePosition(currentTime);
        QPointF planetCenterPos = toSceneCoordinates(planet->getPosition());

        // Обновляем графический элемент планеты
        auto it = planetItems.find(planet->getName());
        if (it != planetItems.end())
        {
            QGraphicsEllipseItem* item = it.value();

            // Устанавливаем трансформацию для центрирования
            QTransform transform;
            transform.translate(planetCenterPos.x(), planetCenterPos.y());
            item->setTransform(transform);
        }

        // Обновляем спутники
        auto satellites = planet->getSatellites();
        for (const auto& satellite : satellites)
        {
            satellite->updatePosition(currentTime);

            QVector2D satelliteAbsolutePos = satellite->getPosition();
            QVector2D planetPos = planet->getPosition();
            QVector2D satelliteRelativePos = satelliteAbsolutePos - planetPos;

            QPointF satelliteRelativeScenePos = toSatelliteOrbitCoordinates(satelliteRelativePos);

            // Позиция спутника относительно центра планеты
            QPointF satelliteScenePos = planetCenterPos + satelliteRelativeScenePos;

            auto satIt = satelliteItems.find(satellite->getName());
            if (satIt != satelliteItems.end())
            {
                QGraphicsEllipseItem* satItem = satIt.value();
                double satRadius = satItem->rect().width() / 2;
                satItem->setPos(satelliteScenePos.x() - satRadius, satelliteScenePos.y() - satRadius);
            }
        }
    }
}

void SolarSystemView::animate()
{
    currentTime += timeSpeed * 86400;
    updatePositions();
}

void SolarSystemView::wheelEvent(QWheelEvent* event)
{
    double scaleFactor = 1.1;
    if (event->angleDelta().y() > 0)
    {
        scale(scaleFactor, scaleFactor);
    }
    else
    {
        scale(1.0 / scaleFactor, 1.0 / scaleFactor);
    }
}

void SolarSystemView::setOrbitScale(double scale)
{
    orbitScale = 1.0 / (5e8 * scale);
    initializeView();
}

void SolarSystemView::setPlanetSizeScale(double scale)
{
    planetSizeScale = 1.0 * scale;
    satelliteSizeScale = 1.0 * scale;
    initializeView();
}

void SolarSystemView::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::RightButton)
    {
        isDragging = true;
        lastMousePoint = event->pos();
        setCursor(Qt::ClosedHandCursor);
    }
    else
    {
        QGraphicsView::mousePressEvent(event);
    }
}

// void SolarSystemView::mouseMoveEvent(QMouseEvent* event)
// {
//     if (isDragging)
//     {
//         QPoint delta = event->pos() - lastMousePos;
//         lastMousePos = event->pos();

//         horizontalScrollBar()->setValue(horizontalScrollBar()->value() - delta.x());
//         verticalScrollBar()->setValue(verticalScrollBar()->value() - delta.y());
//     } else
//     {
//         QGraphicsView::mouseMoveEvent(event);
//     }
// }

void SolarSystemView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::RightButton)
    {
        isDragging = false;
        setCursor(Qt::ArrowCursor);
    }
    else
    {
        QGraphicsView::mouseReleaseEvent(event);
    }
}
