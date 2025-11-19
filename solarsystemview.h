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
    double satelliteOrbitScale;
    double planetSizeScale;
    double satelliteSizeScale;

    // Графические элементы
    // QMap<std::string, QGraphicsEllipseItem*> orbitItems;
    QMap<std::string, QGraphicsPathItem*> orbitItems;
    QMap<std::string, QGraphicsEllipseItem*> planetItems;
    QMap<std::string, QGraphicsEllipseItem*> satelliteItems;
    QMap<std::string, QGraphicsSimpleTextItem*> labelItems;

    // Время моделирования
    double currentTime;
    double timeSpeed;

    // Перемещение камеры
    QPoint lastMousePoint; // в данный момент
    bool isDragging; // не нужно

    void createOrbits();
    void createPlanets();
    void createSatellites();
    void drawPlanetOrbit(const std::shared_ptr<OrbitalObject>& obj, const QColor& color);
    void drawSatelliteOrbit(const std::shared_ptr<Satellite>& satellite, const QColor& color);

    QPointF toSceneCoordinates(const QVector2D& position);
    QPointF toSatelliteSceneCoordinates(const QVector2D& position);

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
