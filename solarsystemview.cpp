#include "solarsystemview.h"
#include <QGraphicsEllipseItem>
#include <QGraphicsSimpleTextItem>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QDebug>


SolarSystemView::SolarSystemView(const std::shared_ptr<SolarSystem> system,
                                 QWidget* parent):
    QGraphicsView(parent), solarSystem(system), currentTime(0),
    timeSpeed(0.01), showLabels(true), showOrbits(true)
{
    scene = new QGraphicsScene(this);
    setScene(scene);

    setRenderHint(QPainter::Antialiasing);
    setDragMode(QGraphicsView::ScrollHandDrag);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setResizeAnchor(QGraphicsView::AnchorUnderMouse);

    objSizeScale = 0.07;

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
    cometItems.clear();
    cometLabelItems.clear();

    double furthestOrbit = findFurthestOrbit();
    double sceneSize = furthestOrbit * orbitScale * 2.5;
    scene->setSceneRect(-sceneSize / 2, -sceneSize / 2, sceneSize, sceneSize);

    createOrbits();
    createPlanets();
    createSatellites();
    createComets();

    updateLabelsVisibility();
    updateOrbitsVisibility();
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
    return std::clamp(scaledSize, 3.0, 25.0) * objSizeScale;
}

double SolarSystemView::calculateSatelliteDisplaySize(double realRadius)
{
    double moonRadius = 1.737e6;
    double scaledSize = std::log(realRadius / moonRadius + 1) * 1.5;
    return std::clamp(scaledSize, 1.0, 5.0) * objSizeScale;
}

void SolarSystemView::createOrbits()
{
    if (!solarSystem) return ;

    auto sun = solarSystem->getSun();
    if (sun)
    {
        double sunSize = 60 * objSizeScale;

        auto sunItem = new QGraphicsEllipseItem(-sunSize / 2, -sunSize / 2,
                                                sunSize, sunSize);
        sunItem->setBrush(QBrush(sun->getColor()));
        sunItem->setPen(QPen(sun->getColor(), 1));
        sunItem->setZValue(100); // 100
        scene->addItem(sunItem);

        auto label = new QGraphicsSimpleTextItem("Солнце");
        label->setPos(-sunSize / 2, -sunSize / 2 - 15);
        label->setBrush(Qt::white);
        label->setZValue(100);

        labelItems["Солнце"] = label;
        scene->addItem(label);
    }

    auto planets = solarSystem->getPlanets();
    for (const auto& planet: planets)
    {
        drawPlanetOrbit(planet);

        auto satellites = planet->getSatellites();
        for (const auto& satellite: satellites)
        {
            drawSatelliteOrbit(satellite);
        }
    }

    auto comets = solarSystem->getComets();
    for (const auto& comet: comets)
    {
        drawCometOrbit(comet);
    }
}

// стоит содать отдельный метод создания путей орбит, для сокращения кода
void SolarSystemView::drawPlanetOrbit(const std::shared_ptr<Planet>& planet)
{
    if (!planet) return;

    auto tmpPlanet = std::make_shared<Planet>(*planet);

    QPainterPath orbitPath;
    bool firstPoint = true;
    int pointsCount = 180;
    double orbitalPeriod = tmpPlanet->getOrbitalPeriod();

    for (int i = 0; i <= pointsCount; i++)
    {
        double timeFrac = static_cast<double>(i) / pointsCount;
        double testTime = timeFrac * orbitalPeriod;

        tmpPlanet->updatePosition(testTime);
        QPointF scenePoint = toSceneCoordinates(tmpPlanet->getPosition());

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
    QPen orbitPen(planet->getColor());
    orbitPen.setWidth(1);
    orbitPen.setStyle(Qt::DotLine);
    orbitItem->setPen(orbitPen);
    orbitItem->setZValue(-10);

    scene->addItem(orbitItem);
    orbitItems[planet->getName()] = orbitItem;
}

// стоит содать отдельный метод создания путей орбит, для сокращения кода
void SolarSystemView::drawSatelliteOrbit(const std::shared_ptr<Satellite>& satellite)
{
    if (!satellite) return;

    auto planet = satellite->getParentPlanet();
    if (!planet) return;

    auto tmpSatellite = std::make_shared<Satellite>(*satellite);

    QPainterPath orbitPath;
    bool firstPoint = true;
    int pointsCount = 90;
    double orbitalPeriod = tmpSatellite->getOrbitalPeriod();

    for (int i = 0; i <= pointsCount; i++) {
        double timeFrac = static_cast<double>(i) / pointsCount;
        double testTime = timeFrac * orbitalPeriod;

        tmpSatellite->updatePosition(testTime);
        QPointF scenePoint = toSatelliteSceneCoordinates(tmpSatellite);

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
    QPen orbitPen(satellite->getColor());
    orbitPen.setWidth(1);
    orbitPen.setStyle(Qt::DotLine);
    orbitItem->setPen(orbitPen);
    orbitItem->setZValue(-15); // -15

    orbitItem->setPos(toSceneCoordinates(planet->getPosition()));

    scene->addItem(orbitItem);
    orbitItems[satellite->getName()] = orbitItem;
}

// стоит содать отдельный метод создания путей орбит, для сокращения кода
void SolarSystemView::drawCometOrbit(const std::shared_ptr<Comet>& comet)
{
    if (!comet) return;

    auto tmpComet = std::make_shared<Comet>(*comet);

    QPainterPath orbitPath;
    bool firstPoint = true;
    int pointsCount = 360;
    double timeRange;
    bool symmetricOrbit = false;

    switch (comet->getOrbitType())
    {
    case Comet::OrbitType::ELLIPTICAL:
        timeRange = comet->getOrbitalPeriod();
        symmetricOrbit = false;
        break;

    case Comet::OrbitType::PARABOLIC:
        timeRange = 1e10;
        symmetricOrbit = true;
        break;

    case Comet::OrbitType::HYPERBOLIC:
        timeRange = 1e9;
        symmetricOrbit = true;
        break;
    }

    for (int i = 0; i <= pointsCount; i++)
    {
        double timeFrac = static_cast<double>(i) / pointsCount;
        double testTime = timeFrac * timeRange;

        tmpComet->updatePosition(testTime);
        QPointF scenePoint = toSceneCoordinates(tmpComet->getPosition());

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

    if (symmetricOrbit)
    {
        tmpComet = std::make_shared<Comet>(*comet);

        for (int i = 0; i <= pointsCount; i++)
        {
            double timeFrac = static_cast<double>(i) / pointsCount;
            double testTime = -timeFrac * timeRange;

            tmpComet->updatePosition(testTime);
            QPointF scenePoint = toSceneCoordinates(tmpComet->getPosition());

            if (i == 0)
            {
                orbitPath.moveTo(scenePoint);
            }
            else
            {
                orbitPath.lineTo(scenePoint);
            }
        }
    }

    QGraphicsPathItem* orbitItem = new QGraphicsPathItem(orbitPath);

    QPen orbitPen;
    switch (comet->getOrbitType())
    {
    case Comet::OrbitType::ELLIPTICAL:
        orbitPen = QPen(QColor(150, 200, 255, 150));
        orbitPen.setStyle(Qt::DotLine);
        break;
    case Comet::OrbitType::PARABOLIC:
        orbitPen = QPen(QColor(255, 200, 100, 150));
        orbitPen.setStyle(Qt::DotLine);
        break;
    case Comet::OrbitType::HYPERBOLIC:
        orbitPen = QPen(QColor(255, 100, 150, 150));
        orbitPen.setStyle(Qt::DotLine);
        break;
    }

    orbitPen.setWidth(1);
    orbitItem->setPen(orbitPen);
    orbitItem->setZValue(-9);

    scene->addItem(orbitItem);
    orbitItems[comet->getName()] = orbitItem;
}

void SolarSystemView::createPlanets()
{
    if (!solarSystem) return ;

    auto planets = solarSystem->getPlanets();
    for (const auto& planet: planets)
    {
        QPointF scenePos = toSceneCoordinates(planet->getPosition());
        double radius = calculatePlanetDisplaySize(planet->getRadius());
        QGraphicsEllipseItem* planetItem = new QGraphicsEllipseItem(
            -radius / 2, -radius / 2, radius, radius);

        planetItem->setBrush(planet->getColor());
        planetItem->setPen(QPen(planet->getColor(), 1));
        planetItem->setZValue(10);
        planetItem->setPos(scenePos);
        scene->addItem(planetItem);
        planetItems[planet->getName()] = planetItem;

        auto label = new QGraphicsSimpleTextItem(QString::fromStdString(planet->getName()));
        label->setBrush(Qt::white);
        label->setZValue(20);
        label->setPos(scenePos + QPoint(8.0, 8.0));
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
            QPointF relativeScenePos = toSatelliteSceneCoordinates(satellite) +
                                       toSceneCoordinates(planet->getPosition());
            double satRadius = calculateSatelliteDisplaySize(satellite->getRadius());
            QGraphicsEllipseItem* satItem = new QGraphicsEllipseItem(
                -satRadius / 2, -satRadius / 2, satRadius, satRadius);

            satItem->setBrush(satellite->getColor());
            satItem->setPen(QPen(satellite->getColor(), 1));
            satItem->setZValue(9);
            satItem->setPos(relativeScenePos);

            scene->addItem(satItem);
            satelliteItems[satellite->getName()] = satItem;

            auto satLabel = new QGraphicsSimpleTextItem(QString::fromStdString(satellite->getName()));
            satLabel->setBrush(Qt::white);
            satLabel->setZValue(19);
            satLabel->setPos(relativeScenePos + QPointF(5.0, 5.0));

            QFont font = satLabel->font();
            font.setPointSizeF(7);
            satLabel->setFont(font);

            scene->addItem(satLabel);
            labelItems[satellite->getName()] = satLabel;
        }
    }
}

void SolarSystemView::createComets()
{
    auto comets = solarSystem->getComets();
    for (const auto& comet: comets)
    {
        double radius = calculatePlanetDisplaySize(comet->getRadius());
        QPointF scenePos = toSceneCoordinates(comet->getPosition());
        QGraphicsEllipseItem* cometItem = new QGraphicsEllipseItem(
            -radius/2, -radius/2, radius, radius);

        cometItem->setBrush(comet->getColor());
        cometItem->setPen(QPen(comet->getColor(), 1));
        cometItem->setZValue(50);
        cometItem->setPos(scenePos);

        scene->addItem(cometItem);
        cometItems[comet->getName()] = cometItem;

        auto label = new QGraphicsSimpleTextItem(QString::fromStdString(comet->getName()));
        label->setBrush(Qt::white);
        label->setZValue(51);
        label->setPos(scenePos + QPointF(5, 5));
        scene->addItem(label);
        cometLabelItems[comet->getName()] = label;
    }
}

void SolarSystemView::addComet(const Comet::InitParams& params, const QColor& color)
{
    solarSystem->addComet(params, color);
    createComets();
    rebuildScene();
}

void SolarSystemView::removeComet()
{
    auto comets = solarSystem->getComets();
    if (!comets.empty())
    {
        auto lastComet = comets.back();
        std::string name = lastComet->getName();
        removeComet(name);
    }
}

void SolarSystemView::removeComet(const std::string& name)
{
    solarSystem->removeComet(name);

    auto cometIt = cometItems.find(name);
    if (cometIt != cometItems.end())
    {
        scene->removeItem(cometIt.value());
        delete cometIt.value();
        cometItems.erase(cometIt);
    }

    auto labelIt = cometLabelItems.find(name);
    if (labelIt != cometLabelItems.end())
    {
        scene->removeItem(labelIt.value());
        delete labelIt.value();
        cometLabelItems.erase(labelIt);
    }

    auto orbitIt = orbitItems.find(name);
    if (orbitIt != orbitItems.end())
    {
        scene->removeItem(orbitIt.value());
        delete orbitIt.value();
        orbitItems.erase(orbitIt);
    }

    rebuildScene();
}

QPointF SolarSystemView::toSceneCoordinates(const QVector2D& position)
{
    return QPointF(position.x() * orbitScale, position.y() * orbitScale);
}

// МОЖЕТ СТОИТ ЕЩЕ ПОМЕНЯТЬ ДЛЯ НАГЛЯДНОСТИ
QPointF SolarSystemView::toSatelliteSceneCoordinates(const std::shared_ptr<Satellite>& satellite)
{
    auto planet = satellite->getParentPlanet();
    QVector2D relativePos = satellite->getRelativePosition();
    double planetScaledSize = calculatePlanetDisplaySize(planet->getRadius()) / orbitScale;
    double orbitRadius = relativePos.length() + planetScaledSize;
    double scaleFactor = orbitRadius / (relativePos.length() *
                             std::log(satellite->getSemiMajorAxis() + 1) * 0.07);
    QVector2D scaledRelativePos = relativePos * scaleFactor;
    return toSceneCoordinates(scaledRelativePos);

    // ОДИН ИЗ БОЛЕЕ-МЕНЕЕ ВАРИАНТОВ
    // auto planet = satellite->getParentPlanet();
    // QVector2D relativePos = satellite->getRelativePosition();

    // // Базовый масштаб для разделения орбит
    // double baseScale = 10.0; // Увеличиваем базовый масштаб

    // // Используем логарифмическое масштабирование для лучшего разделения орбит
    // double distance = relativePos.length();
    // double logDistance = std::log(distance + 1.0);

    // // Масштабирующий коэффициент, который увеличивается с расстоянием
    // double scaleFactor = baseScale * (1.0 + logDistance * 0.5);

    // // Минимальный масштаб чтобы орбиты не сливались
    // scaleFactor = std::max(scaleFactor, 30.0);

    // QVector2D scaledRelativePos = relativePos * scaleFactor;
    // return toSceneCoordinates(scaledRelativePos);
}

void SolarSystemView::updateComets()
{
    auto comets = solarSystem->getComets();
    for (const auto& comet: comets)
    {
        comet->updatePosition(comet->getSimulationTime());
        QPointF scenePos = toSceneCoordinates(comet->getPosition());

        if (comet->getOrbitType() != Comet::OrbitType::ELLIPTICAL
            && (abs(scenePos.x()) > 1e13 * orbitScale || abs(scenePos.y()) > 1e13 * orbitScale))
        {
            removeComet(comet->getName());
            continue;
        }

        auto it = cometItems.find(comet->getName());
        if (it != cometItems.end())
        {
            QGraphicsEllipseItem* item = it.value();
            item->setPos(scenePos.x(), scenePos.y());
        }

        auto labelIt = cometLabelItems.find(comet->getName());
        if (labelIt != cometLabelItems.end())
        {
            labelIt.value()->setPos(scenePos + QPointF(5, 5));
        }

        comet->setSimulationTime(timeSpeed);
    }
}

void SolarSystemView::updatePositions()
{
    auto planets = solarSystem->getPlanets();
    for (const auto& planet : planets)
    {
        planet->updatePosition(currentTime);
        QPointF planetCenterPos = toSceneCoordinates(planet->getPosition());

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

        auto satellites = planet->getSatellites();
        for (const auto& satellite : satellites)
        {
            satellite->updatePosition(currentTime);
            QPointF relativeScenePos = toSatelliteSceneCoordinates(satellite) + planetCenterPos;

            auto satIt = satelliteItems.find(satellite->getName());
            if (satIt != satelliteItems.end())
            {
                QGraphicsEllipseItem* satItem = satIt.value();
                satItem->setPos(relativeScenePos);
            }

            auto satItLabel = labelItems.find(satellite->getName());
            if (satItLabel != labelItems.end())
            {
                QGraphicsSimpleTextItem* label = satItLabel.value();
                label->setPos(relativeScenePos + QPointF(5.0, 5.0));
            }

            auto satItOribt = orbitItems.find(satellite->getName());
            if (satItOribt != orbitItems.end())
            {
                QGraphicsPathItem* orbitItem = satItOribt.value();
                orbitItem->setPos(planetCenterPos);
            }
        }
    }

    updateComets();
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

    if (viewSize.width() <= 100 || viewSize.height() <= 100)
    {
        viewSize = QSize(1600, 900);
    }

    double usableWidth = viewSize.width() * 0.8;
    double usableHeight = viewSize.height() * 0.8;
    double minUsableSize = std::min(usableWidth, usableHeight);

    orbitScale = minUsableSize / (2 * furthestOrbit);
    // satelliteOrbitScale = orbitScale * 15;
}

void SolarSystemView::updateLabelsVisibility()
{
    for (auto it = labelItems.begin(); it != labelItems.end(); it++)
    {
        it.value()->setVisible(showLabels);
    }

    for (auto it = cometLabelItems.begin(); it != cometLabelItems.end(); it++)
    {
        it.value()->setVisible(showLabels);
    }
}

void SolarSystemView::updateOrbitsVisibility()
{
    for (auto it = orbitItems.begin(); it != orbitItems.end(); it++)
    {
        it.value()->setVisible(showOrbits);
    }
}

void SolarSystemView::toggleLabels()
{
    showLabels = !showLabels;
    updateLabelsVisibility();
}

void SolarSystemView::toggleOrbits()
{
    showOrbits = !showOrbits;
    updateOrbitsVisibility();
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
        // satelliteOrbitScale *= orbitScaleFactor;
        objSizeScale *= planetScaleFactor;
    }
    else
    {
        orbitScale /= orbitScaleFactor;
        // satelliteOrbitScale /= orbitScaleFactor;
        objSizeScale /= planetScaleFactor;
    }

    orbitScale = std::clamp(orbitScale, 1.0 / 2e10, 1.0 / 2e8);
    // satelliteOrbitScale = std::clamp(satelliteOrbitScale, orbitScale * 9, orbitScale * 10);
    objSizeScale = std::clamp(objSizeScale, 0.05, 4.7);

    if (std::abs(orbitScale - oldOrbitScale) > 1e-20)
    {
        rebuildScene();
    }
}
