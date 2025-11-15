#include "solarsystemview.h"
#include <QGraphicsEllipseItem>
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

    distanceScale = 1.0 / 1e9;
    sizeScale = 1.0 / 1e6; // разобраться с масштабами

    animationTimer = new QTimer(this);
    connect(animationTimer, &QTimer::timeout, this, &SolarSystemView::animate);
    animationTimer->start(16);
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

    createOrbits();
    createPlanets();
    // createSatellites();
    centerOn(0, 0);
}

void SolarSystemView::createOrbits()
{
    if (!solarSystem) return ;

    auto sun = solarSystem->getSun();
    if (sun)
    {
        auto sunItem = new QGraphicsEllipseItem(-5, -5, 10, 10);
        sunItem->setBrush(Qt::yellow);
        sunItem->setPen(QPen(Qt::yellow, 1));
        sunItem->setZValue(-10);
        scene->addItem(sunItem);
    }

    auto planets = solarSystem->getPlanets();
    for (const auto& planet: planets)
    {
        drawOrbit(planet, planet->getColor());

        auto satellites = planet->getSatellites();
        for (const auto& satellite: satellites)
        {
            drawOrbit(satellite, satellite->getColor());
        }
    }
}

void SolarSystemView::drawOrbit(const std::shared_ptr<OrbitalObject>& obj,
                                 const QColor& color)
{
    if (!obj) return ;

    double a = obj->getSemiMajorAxis() * distanceScale;
    double e = obj->getEccentricity();
    double b = a * sqrt(1 - e * e);

    QGraphicsEllipseItem* orbitItem = new QGraphicsEllipseItem(-a, -b, 2 * a, 2 * b);
    orbitItem->setPen(QPen(color, 1, Qt::DotLine));
    orbitItem->setZValue(-1);

    scene->addItem(orbitItem);
    orbitItems[obj->getName()] = orbitItem;
}

void SolarSystemView::createPlanets()
{
    if (!solarSystem) return ;

    auto planets = solarSystem->getPlanets();
    for (const auto& planet: planets)
    {
        double radius = std::max(planet->getRadius() * sizeScale, 2.0);

        QGraphicsEllipseItem* planetItem = new QGraphicsEllipseItem(
            -radius, -radius, 2 * radius, 2 * radius);
        planetItem->setBrush(planet->getColor());
        planetItem->setPen(QPen(Qt::black, 1));
        planetItem->setZValue(1);

        scene->addItem(planetItem);
        planetItems[planet->getName()] = planetItem;

        auto satellites = planet->getSatellites();
        for (const auto& satellite: satellites)
        {
            double satRadius = std::max(satellite->getRadius() * sizeScale, 1.0);

            QGraphicsEllipseItem* satelliteItem = new QGraphicsEllipseItem(
                -satRadius, -satRadius, 2 * satRadius, 2 * satRadius);
            satelliteItem->setBrush(satellite->getColor());
            satelliteItem->setPen(QPen(Qt::black, 0.5));
            satelliteItem->setZValue(2);

            scene->addItem(planetItem);
            satelliteItems[satellite->getName()] = satelliteItem;
        }
    }
}

// void SolarSystemView::createSatellites()
// {
// }

QPointF SolarSystemView::toSceneCoordinates(const QVector2D& position)
{
    return QPointF(position.x() * distanceScale, position.y() * distanceScale);
}

void SolarSystemView::updatePositions()
{
    auto planets = solarSystem->getPlanets();
    for (const auto& planet: planets)
    {
        planet->updatePosition(currentTime);
        QPointF scenePos = toSceneCoordinates(planet->getPosition());

        auto it = planetItems.find(planet->getName());
        if (it != planetItems.end())
        {
            QGraphicsEllipseItem* item = it.value();
            double radius = item->rect().width() / 2;
            item->setPos(scenePos.x() - radius, scenePos.y() - radius);
        }

        auto satellites = planet->getSatellites();
        for (const auto& satellite: satellites)
        {
            satellite->updatePosition(currentTime);
            QPointF satScenePos = toSceneCoordinates(satellite->getPosition());

            auto satIt = satelliteItems.find(satellite->getName());
            if (satIt != satelliteItems.end())
            {
                QGraphicsEllipseItem* satItem = satIt.value();
                double satRadius = satItem->rect().width() / 2;
                satItem->setPos(satScenePos.x() - satRadius, satScenePos.y() - satRadius);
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
    double scaleFactor = 1.15;
    if (event->angleDelta().y() > 0)
    {
        scale(scaleFactor, scaleFactor);
    }
    else
    {
        scale(1.0 / scaleFactor, 1.0 / scaleFactor);
    }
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
//         QPoint delta = event->pos() - lastMousePoint;
//         lastMousePoint = event->pos();
//         // horizontalScrollBar()->setValue(horizontalScrollBar()->value() - delta.x());
//         // verticalScrollBar()->setValue(verticalScrollBar()->value() - delta.y());
//         // horizontalScrollBar();
//     }
//     else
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
