#ifndef SOLARSYSTEMVIEW_H
#define SOLARSYSTEMVIEW_H

#include "solarsystem.h"
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QTimer>
#include <QMap>


class SolarSystemView : public QGraphicsView
{
    Q_OBJECT

private:
    std::shared_ptr<SolarSystem> solarSystem;
    QGraphicsScene* scene;
    QTimer* animationTimer;

    // Параметры масштабирования
    double orbitScale;
    // double satelliteOrbitScale; // под вопросом
    double objSizeScale;

    // Графические элементы
    QMap<std::string, QGraphicsPathItem*> orbitItems;
    QMap<std::string, QGraphicsEllipseItem*> planetItems;
    QMap<std::string, QGraphicsEllipseItem*> satelliteItems;
    QMap<std::string, QGraphicsSimpleTextItem*> labelItems;

    // Время моделирования
    double currentTime;
    double timeSpeed;

    void createOrbits();
    void createPlanets();
    void createSatellites();
    void drawPlanetOrbit(const std::shared_ptr<Planet>& planet);
    void drawSatelliteOrbit(const std::shared_ptr<Satellite>& satellite);

    QPointF toSceneCoordinates(const QVector2D& position);
    QPointF toSatelliteSceneCoordinates(const std::shared_ptr<Satellite>& satellite);

    double calculatePlanetDisplaySize(double realRadius);
    double calculateSatelliteDisplaySize(double realRadius);
    void calculateAutoScale();
    double findFurthestOrbit();

public:
    SolarSystemView(std::shared_ptr<SolarSystem> system, QWidget* parent = nullptr);
    ~SolarSystemView();

    void initializeView();
    void rebuildScene();
    void updatePositions();

    double getTimeSpeed() { return timeSpeed; }

    void setTimeSpeed(double speed) { timeSpeed = speed; }

protected:
    void wheelEvent(QWheelEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void animate();
};

#endif // SOLARSYSTEMVIEW_H
