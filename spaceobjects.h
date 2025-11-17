#ifndef SPACEOBJECTS_H
#define SPACEOBJECTS_H

#include <memory>
#include <string>
#include <vector>
#include <QVector2D>
#include <QColor>


class SpaceObject
{
protected:
    // Физические параметры
    std::string name;
    double mass;
    double radius;

    // Параметры отображения
    QVector2D position;
    QColor color;
    double visualScale; // возможно не понадобится

public:
    SpaceObject(const std::string& name, double mass,
                double radius, const QColor& color = Qt::white);
    virtual ~SpaceObject() = default;

    std::string getName() { return name; }
    double getMass() { return mass; }
    double getRadius() { return radius; }
    QVector2D getPosition() { return position; }
    QColor getColor() { return color; }

    void setPosition(double x, double y) { position = QVector2D(x, y); }
};


class OrbitalObject: public SpaceObject
{
protected:
    // Орбитральные параметры
    double semiMajorAxis;
    double eccentricity;
    double argumentOfPeriapsis;
    double orbitalPeriod;

public:
    OrbitalObject(const std::string& name, double mass,
                  double radius, double sma, double eccent,
                  double argOfPeri, const QColor& color = Qt::white);
    ~OrbitalObject() = default;

    virtual void updatePosition(double currentTime);
    virtual void calculateOrbitalPeriod(double centralObjectMass);

    double getSemiMajorAxis() { return semiMajorAxis; }
    double getEccentricity() { return eccentricity; }
    double getArgumentOfPeriapsis() { return argumentOfPeriapsis; }
    double getOrbitalPeriod() { return orbitalPeriod; }

private:
    double solveKeplerEquation(double M, double e);
    QVector2D calculatePositionFromTrueAnomaly(double trueAnomaly);
    QVector2D applyOrbitalTransformations(QVector2D& orbitPlanePos);
};


class Star: public SpaceObject
{
private:
    double coronaRadius;
    QColor coronaColor;

public:
    Star(const std::string& name, double mass,
         double radius, const QColor& color = Qt::yellow);
    ~Star() = default;
};


class Satellite;

class Planet: public OrbitalObject
{
private:
    std::vector<std::shared_ptr<Satellite>> satellites;
    double ringRadius;

public:
    Planet(const std::string& name, double mass,
           double radius, double sma, double eccent,
           double argOfPeri, const QColor& color = Qt::gray);
    ~Planet() = default;

    void addSatellite(std::shared_ptr<Satellite> satellite);
    void removeSatellite(std::shared_ptr<Satellite> satellite);

    std::vector<std::shared_ptr<Satellite>> getSatellites() { return satellites; };
    double getRingRadius() { return ringRadius; }

    void setRingRadius(double radius) { ringRadius = radius; }
};


class Satellite: public OrbitalObject,
                 public std::enable_shared_from_this<Satellite> // возможно стоит убрать
{
private:
    std::weak_ptr<Planet> parentPlanet;
    QVector2D relativePosition;

public:
    Satellite(std::shared_ptr<Planet> parentPlanet, const std::string& name,
              double mass, double radius, double sma, double eccent,
              const QColor& color = Qt::white);
    ~Satellite() = default;

    void updatePosition(double currentTime) override;
    void calculateOrbitalPeriod(double centralObjectMass) override;

    std::shared_ptr<Planet> getParentPlanet() { return parentPlanet.lock(); }
    QVector2D getRelativePosition() const { return relativePosition; }
};

#endif // SPACEOBJECTS_H
