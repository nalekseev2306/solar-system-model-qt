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
    double orbitScale;       // Масштаб для орбит (реальный)
    double planetSizeScale;  // Увеличенный масштаб для размеров планет
    double satelliteSizeScale; // Масштаб для спутников

    // Минимальные размеры для видимости
    double minPlanetSize;
    double minSatelliteSize;

    // Графические элементы
    QMap<std::string, QGraphicsEllipseItem*> orbitItems;
    QMap<std::string, QGraphicsEllipseItem*> planetItems;
    QMap<std::string, QGraphicsEllipseItem*> satelliteItems;
    QMap<std::string, QGraphicsSimpleTextItem*> labelItems;

    // Время моделирования
    double currentTime;
    double timeSpeed;

    // Перемещение камеры
    QPoint lastMousePoint;
    bool isDragging;

    void createOrbits();
    void createPlanets();
    void createSatellites();
    void drawOrbit(const std::shared_ptr<OrbitalObject>& obj, const QColor& color);
    QPointF toSceneCoordinates(const QVector2D& position);
    QPointF toSatelliteOrbitCoordinates(const QVector2D& relativePosition);
    double calculatePlanetDisplaySize(double realRadius);
    double calculateSatelliteDisplaySize(double realRadius);

public:
    SolarSystemView(std::shared_ptr<SolarSystem> system, QWidget* parent = nullptr);
    ~SolarSystemView();

    void initializeView();
    void updatePositions();

    double getTimeSpeed() { return timeSpeed; }

    void setTimeSpeed(double speed) { timeSpeed = speed; }

    void setOrbitScale(double scale);
    void setPlanetSizeScale(double scale);

protected:
    void wheelEvent(QWheelEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    // void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private slots:
    void animate();
};

#endif // SOLARSYSTEMVIEW_H
