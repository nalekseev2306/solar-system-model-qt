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

    planetSizeScale = 0.07; // сделать один sizeScale
    satelliteSizeScale = 0.07;

    animationTimer = new QTimer(this);
    connect(animationTimer, &QTimer::timeout, this, &SolarSystemView::animate);
    animationTimer->start(33);
}

SolarSystemView::~SolarSystemView()
{
    animationTimer->stop();
}

void SolarSystemView::rebuildScene()
{
    scene->clear();
    orbitItems.clear();
    planetItems.clear();
    satelliteItems.clear();
    labelItems.clear();

    double furthestOrbit = findFurthestOrbit();
    double sceneSize = furthestOrbit * orbitScale * 2.5;
    scene->setSceneRect(-sceneSize / 2, -sceneSize / 2, sceneSize, sceneSize);

    createOrbits();
    createPlanets();
    createSatellites();
}

void SolarSystemView::initializeView()
{
    calculateAutoScale();
    rebuildScene();
    centerOn(0, 0);
}

double SolarSystemView::calculatePlanetDisplaySize(double realRadius)
{
    double earthRadius = 6.371e6;
    double scaledSize = std::log(realRadius / earthRadius + 1) * 8.0;
    return std::clamp(scaledSize, 3.0, 25.0) * planetSizeScale;
}

double SolarSystemView::calculateSatelliteDisplaySize(double realRadius)
{
    double moonRadius = 1.737e6;
    double scaledSize = std::log(realRadius / moonRadius + 1) * 1.5;
    return std::clamp(scaledSize, 1.0, 5.0) * satelliteSizeScale;
}

void SolarSystemView::createOrbits()
{
    if (!solarSystem) return ;

    auto sun = solarSystem->getSun();
    if (sun)
    {
        double sunDisplaySize = 60 * planetSizeScale;

        auto sunItem = new QGraphicsEllipseItem(-sunDisplaySize / 2, -sunDisplaySize / 2,
                                                sunDisplaySize, sunDisplaySize);
        sunItem->setBrush(QBrush(sun->getColor()));
        sunItem->setPen(QPen(sun->getColor(), 1));
        sunItem->setZValue(100); // 100
        scene->addItem(sunItem);

        auto label = new QGraphicsSimpleTextItem("Солнце");
        label->setPos(-sunDisplaySize / 2, -sunDisplaySize / 2 - 15);
        label->setBrush(Qt::white);
        label->setZValue(100);
        scene->addItem(label);
    }

    auto planets = solarSystem->getPlanets();
    for (const auto& planet: planets)
    {
        drawPlanetOrbit(planet, planet->getColor());

        auto satellites = planet->getSatellites();
        for (const auto& satellite: satellites)
        {
            drawSatelliteOrbit(satellite, satellite->getColor());
        }
    }
}

// стоит содать отдельный метод создания путей орбит, для сокращения кода
void SolarSystemView::drawPlanetOrbit(const std::shared_ptr<OrbitalObject>& obj,
                                      const QColor& color)
{
    if (!obj) return;

    auto tempObj = std::make_shared<OrbitalObject>(*obj);

    QPainterPath orbitPath;
    bool firstPoint = true;
    int pointsCount = 180;
    double orbitalPeriod = tempObj->getOrbitalPeriod();

    for (int i = 0; i <= pointsCount; i++)
    {
        double timeFraction = static_cast<double>(i) / pointsCount;
        double testTime = timeFraction * orbitalPeriod;

        tempObj->updatePosition(testTime);
        QPointF scenePoint = toSceneCoordinates(tempObj->getPosition());

        if (firstPoint)
        {
            orbitPath.moveTo(scenePoint);
            firstPoint = false;
        }
        else
        {
            orbitPath.lineTo(scenePoint);
        }
    }

    QGraphicsPathItem* orbitItem = new QGraphicsPathItem(orbitPath);
    QPen orbitPen(color);
    orbitPen.setWidth(1);
    orbitPen.setStyle(Qt::DotLine);
    orbitItem->setPen(orbitPen);
    orbitItem->setZValue(-10);

    scene->addItem(orbitItem);
    orbitItems[obj->getName()] = orbitItem;
}

void SolarSystemView::drawSatelliteOrbit(const std::shared_ptr<Satellite>& satellite,
                                         const QColor& color)
{
    if (!satellite) return;

    auto planet = satellite->getParentPlanet();
    if (!planet) return;

    auto tempSatellite = std::make_shared<Satellite>(*satellite);

    QPainterPath orbitPath;
    bool firstPoint = true;
    int pointsCount = 90;
    double orbitalPeriod = tempSatellite->getOrbitalPeriod();

    for (int i = 0; i <= pointsCount; i++) {
        double timeFraction = static_cast<double>(i) / pointsCount;
        double testTime = timeFraction * orbitalPeriod;

        tempSatellite->updatePosition(testTime);

        QVector2D relativePos = tempSatellite->getPosition() - planet->getPosition();
        double planetDisplaySize = calculatePlanetDisplaySize(planet->getRadius());
        double planetSizeInOrbitUnits = planetDisplaySize / orbitScale;
        double orbitRadius = relativePos.length() + planetSizeInOrbitUnits;

        if (relativePos.length() > 0)
        {
            double scaleFactor = orbitRadius / (relativePos.length() *
                                    std::log(satellite->getSemiMajorAxis() + 1) * 0.08);
            QVector2D scaledRelativePos = relativePos * scaleFactor;
            QPointF relativeScenePos = toSceneCoordinates(scaledRelativePos);

            if (firstPoint)
            {
                orbitPath.moveTo(relativeScenePos);
                firstPoint = false;
            }
            else
            {
                orbitPath.lineTo(relativeScenePos);
            }
        }

    }

    QGraphicsPathItem* orbitItem = new QGraphicsPathItem(orbitPath);
    QPen orbitPen(color);
    orbitPen.setWidth(1);
    orbitPen.setStyle(Qt::DotLine);
    orbitItem->setPen(orbitPen);
    orbitItem->setZValue(-15); // -15

    orbitItem->setPos(toSceneCoordinates(planet->getPosition()));

    scene->addItem(orbitItem);
    orbitItems[satellite->getName()] = orbitItem;
}

void SolarSystemView::createPlanets()
{
    if (!solarSystem) return ;

    auto planets = solarSystem->getPlanets();
    for (const auto& planet: planets)
    {
        double radius = calculatePlanetDisplaySize(planet->getRadius());
        QGraphicsEllipseItem* planetItem = new QGraphicsEllipseItem(
            -radius / 2, -radius / 2, radius, radius);

        planetItem->setBrush(planet->getColor());
        planetItem->setPen(QPen(planet->getColor(), 0.5));
        planetItem->setZValue(10);
        planetItem->setPos(toSceneCoordinates(planet->getPosition()));
        scene->addItem(planetItem);
        planetItems[planet->getName()] = planetItem;

        auto label = new QGraphicsSimpleTextItem(QString::fromStdString(planet->getName()));
        label->setBrush(Qt::white);
        label->setZValue(20);
        label->setPos(toSceneCoordinates(planet->getPosition()) + QPoint(8.0, 8.0));
        scene->addItem(label);
        labelItems[planet->getName()] = label;
    }
}

// с новыми орбитами нужно вычислять новые позиции планет
void SolarSystemView::createSatellites()
{
    if (!solarSystem) return;

    auto planets = solarSystem->getPlanets();
    for (const auto& planet : planets)
    {
        auto satellites = planet->getSatellites();
        for (const auto& satellite : satellites)
        {
            // засунуть этот код в отделбный метод
            QVector2D satelliteRelativePos = satellite->getPosition() - planet->getPosition();
            double planetDisplaySize = calculatePlanetDisplaySize(planet->getRadius());
            double planetSizeInOrbitUnits = planetDisplaySize / orbitScale;
            double orbitRadius = satelliteRelativePos.length() + planetSizeInOrbitUnits;
            double scaleFactor = orbitRadius / (satelliteRelativePos.length() *
                                    std::log(satellite->getSemiMajorAxis() + 1)* 0.08);
            QVector2D scaledRelativePos = satelliteRelativePos * scaleFactor;
            QPointF relativeScenePos = toSceneCoordinates(scaledRelativePos) + toSceneCoordinates(planet->getPosition());
            // ...

            double satRadius = calculateSatelliteDisplaySize(satellite->getRadius());
            QGraphicsEllipseItem* satItem = new QGraphicsEllipseItem(
                -satRadius / 2, -satRadius / 2, satRadius, satRadius);

            satItem->setBrush(satellite->getColor());
            satItem->setPen(QPen(satellite->getColor(), 1.0));
            satItem->setZValue(10);
            satItem->setPos(toSatelliteSceneCoordinates(satellite->getPosition()));

            scene->addItem(satItem);
            satelliteItems[satellite->getName()] = satItem;

            // Лейблы для спутников
            auto satLabel = new QGraphicsSimpleTextItem(QString::fromStdString(satellite->getName()));
            satLabel->setBrush(Qt::white);
            satLabel->setZValue(20);
            satLabel->setPos(relativeScenePos + QPointF(5.0, 5.0));

            // Уменьшаем шрифт для спутников
            QFont font = satLabel->font();
            font.setPointSizeF(7);
            satLabel->setFont(font);

            scene->addItem(satLabel);
            labelItems[satellite->getName()] = satLabel;
        }
    }
}

QPointF SolarSystemView::toSceneCoordinates(const QVector2D& position)
{
    return QPointF(position.x() * orbitScale, position.y() * orbitScale);
}

QPointF SolarSystemView::toSatelliteSceneCoordinates(const QVector2D& position)
{
    return QPointF(position.x() * satelliteOrbitScale,
                   position.y() * satelliteOrbitScale);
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
            item->setPos(planetCenterPos);
        }

        auto labelIt = labelItems.find(planet->getName());
        if (labelIt != labelItems.end())
        {
            QGraphicsSimpleTextItem* label = labelIt.value();
            label->setPos(planetCenterPos + QPointF(8.0, 8.0));
        }

        // Обновляем спутники
        auto satellites = planet->getSatellites();
        for (const auto& satellite : satellites)
        {
            satellite->updatePosition(currentTime);

            // отдельный метод
            QVector2D satelliteRelativePos = satellite->getPosition() - planet->getPosition();
            double planetDisplaySize = calculatePlanetDisplaySize(planet->getRadius());
            double planetSizeInOrbitUnits = planetDisplaySize / orbitScale;
            double orbitRadius = satelliteRelativePos.length() + planetSizeInOrbitUnits;
            double scaleFactor = orbitRadius / (satelliteRelativePos.length() *
                                    std::log(satellite->getSemiMajorAxis() + 1) * 0.08);
            QVector2D scaledRelativePos = satelliteRelativePos * scaleFactor;
            QPointF relativeScenePos = toSceneCoordinates(scaledRelativePos) + planetCenterPos;
            // ...

            auto satIt = satelliteItems.find(satellite->getName());
            if (satIt != satelliteItems.end())
            {
                QGraphicsEllipseItem* satItem = satIt.value();
                satItem->setPos(relativeScenePos);
            }

            auto satLabel = labelItems.find(satellite->getName());
            if (satLabel != labelItems.end())
            {
                QGraphicsSimpleTextItem* label = satLabel.value();
                label->setPos(relativeScenePos + QPointF(5.0, 5.0));
            }

            auto orbitIt = orbitItems.find(satellite->getName());
            if (orbitIt != orbitItems.end())
            {
                QGraphicsPathItem* orbitItem = orbitIt.value();
                orbitItem->setPos(planetCenterPos);
            }
        }
    }
}

double SolarSystemView::findFurthestOrbit()
{
    if (!solarSystem) return 0.0;

    double maxOrbit = 0.0;

    auto planets = solarSystem->getPlanets();
    for (const auto& planet : planets)
    {
        maxOrbit = std::max(maxOrbit, planet->getSemiMajorAxis());
    }

    return maxOrbit;
}

void SolarSystemView::calculateAutoScale()
{
    if (!solarSystem) return;

    double furthestOrbit = findFurthestOrbit();
    if (furthestOrbit <= 0.0) return;

    QSize viewSize = size();

    if (viewSize.width() <= 100 || viewSize.height() <= 100) {
        viewSize = QSize(1600, 800);
    }

    double usableWidth = viewSize.width() * 0.8;
    double usableHeight = viewSize.height() * 0.8;
    double minUsableSize = std::min(usableWidth, usableHeight);

    orbitScale = minUsableSize / (2 * furthestOrbit);
    satelliteOrbitScale = orbitScale * 15;
}

void SolarSystemView::animate()
{
    currentTime += timeSpeed * 86400;
    updatePositions();
}

void SolarSystemView::wheelEvent(QWheelEvent* event)
{
    double orbitScaleFactor = 1.035;
    double planetScaleFactor = 1.035;
    double oldOrbitScale = orbitScale;

    if (event->angleDelta().y() > 0)
    {
        orbitScale *= orbitScaleFactor;
        satelliteOrbitScale *= orbitScaleFactor;
        planetSizeScale *= planetScaleFactor;
        satelliteSizeScale *= planetScaleFactor;
    }
    else
    {
        orbitScale /= orbitScaleFactor;
        satelliteOrbitScale /= orbitScaleFactor;
        planetSizeScale /= planetScaleFactor;
        satelliteSizeScale /= planetScaleFactor;
    }

    orbitScale = std::clamp(orbitScale, 1.0 / 2e10, 1.0 / 2e8);
    satelliteOrbitScale = std::clamp(satelliteOrbitScale, orbitScale * 9, orbitScale * 10);

    planetSizeScale = std::clamp(planetSizeScale, 0.05, 4.7);
    satelliteSizeScale = std::clamp(satelliteSizeScale, 0.05, 4.7);

    if (std::abs(orbitScale - oldOrbitScale) > 1e-20) {
        rebuildScene();
    }
}

void SolarSystemView::resizeEvent(QResizeEvent* event)
{
    QGraphicsView::resizeEvent(event);

    // if (solarSystem && solarSystem->getPlanets().size() > 0)
    // {
    //     QPointF oldCenter = mapToScene(viewport()->rect().center());

    //     calculateAutoScale();
    //     updateZoom();

    //     centerOn(oldCenter);
    // }
}
