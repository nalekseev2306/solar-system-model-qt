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

    QMap<std::string, QGraphicsEllipseItem*> cometItems; // добавил эти 2 строки
    QMap<std::string, QGraphicsSimpleTextItem*> cometLabelItems;

    // Время моделирования
    double currentTime;
    double timeSpeed;

    void createOrbits();
    void createPlanets();
    void createSatellites();
    void drawPlanetOrbit(const std::shared_ptr<Planet>& planet);
    void drawSatelliteOrbit(const std::shared_ptr<Satellite>& satellite);

    void drawCometOrbit(const std::shared_ptr<Comet>& comet); // добавил эту строку

    void createComets(); // добавил эти 3 строки
    void updateComets();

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

    void addComet(const std::string& name); // добавил эти 3 строки
    void addComet(const Comet::InitParams& params,
                        const QColor& color = QColor(200, 230, 255));
    void removeComet();

    double getTimeSpeed() { return timeSpeed; }

    void setTimeSpeed(double speed) { timeSpeed = speed; }

protected:
    void wheelEvent(QWheelEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void animate();
};

#endif // SOLARSYSTEMVIEW_H
