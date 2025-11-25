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
    double objSizeScale;
    // double satelliteOrbitScale; // под вопросом

    // Время моделирования
    double currentTime;
    double timeSpeed;

    // Параметры отображения
    bool showLabels;
    bool showOrbits;

    // Графические элементы
    QGraphicsSimpleTextItem* sunLabelItem;
    QMap<std::string, QGraphicsPathItem*> orbitItems;
    QMap<std::string, QGraphicsEllipseItem*> planetItems;
    QMap<std::string, QGraphicsEllipseItem*> satelliteItems;
    QMap<std::string, QGraphicsSimpleTextItem*> labelItems;
    QMap<std::string, QGraphicsEllipseItem*> cometItems;
    QMap<std::string, QGraphicsSimpleTextItem*> cometLabelItems;

public:
    SolarSystemView(std::shared_ptr<SolarSystem> system, QWidget* parent = nullptr);
    ~SolarSystemView();

    void initializeView();
    void rebuildScene();
    void updatePositions();

    void addComet(const std::string& name);
    void addComet(const Comet::InitParams& params,
                        const QColor& color = QColor(200, 230, 255));
    void removeComet();

    void toggleLabels();
    void toggleOrbits();
    bool areLabelsVisible() { return showLabels; }
    bool areOrbitsVisible() { return showOrbits; }

    double getTimeSpeed() { return timeSpeed; }
    void setTimeSpeed(double speed) { timeSpeed = speed; }

private:
    QPointF toSceneCoordinates(const QVector2D& position);
    QPointF toSatelliteSceneCoordinates(const std::shared_ptr<Satellite>& satellite);

    double calculatePlanetDisplaySize(double realRadius);
    double calculateSatelliteDisplaySize(double realRadius);
    void calculateAutoScale();
    double findFurthestOrbit();

    void createPlanets();
    void createSatellites();
    void createComets();

    void createOrbits();
    void drawPlanetOrbit(const std::shared_ptr<Planet>& planet);
    void drawSatelliteOrbit(const std::shared_ptr<Satellite>& satellite);
    void drawCometOrbit(const std::shared_ptr<Comet>& comet);

    void updateComets();

    void updateLabelsVisibility();
    void updateOrbitsVisibility();

protected:
    void wheelEvent(QWheelEvent* event) override;

private slots:
    void animate();
};

#endif // SOLARSYSTEMVIEW_H
