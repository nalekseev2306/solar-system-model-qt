#ifndef SPACEOBJECTS_H
#define SPACEOBJECTS_H

#include <memory>
#include <string>
#include <vector>
#include <QVector2D>
#include <QColor>


namespace Constants
{
    constexpr double G = 6.67430e-11;
    constexpr double MU = 1.32712e20;
    constexpr double SUN_MASS = 1.32712e20;
}


class SpaceObject
{
protected:
    std::string name;
    double mass;
    double radius;
    QVector2D position;
    QColor color;

public:
    SpaceObject(const std::string& name, double mass,
                double radius, const QColor& color = Qt::white);
    ~SpaceObject() = default;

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

protected:
    double solveKeplerEquation(double M, double e);
    QVector2D calculatePositionFromTrueAnomaly(double trueAnomaly);
    QVector2D applyOrbitalTransformations(QVector2D& orbitPlanePos);

    static bool isValidNumber(double value);
};


class Star: public SpaceObject
{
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

public:
    Planet(const std::string& name, double mass,
           double radius, double sma, double eccent,
           double argOfPeri, const QColor& color = Qt::gray);
    ~Planet() = default;

    void addSatellite(const std::shared_ptr<Satellite>& satellite);
    void removeSatellite(const std::shared_ptr<Satellite>& satellite);

    std::vector<std::shared_ptr<Satellite>> getSatellites() { return satellites; };
};


class Satellite: public OrbitalObject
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


class Comet: public OrbitalObject
{
public:
    struct InitParams
    {
        std::string name;
        QVector2D position;
        QVector2D velocity;
    };

    enum class OrbitType
    {
        ELLIPTICAL,
        PARABOLIC,
        HYPERBOLIC
    };

private:
    OrbitType orbitType;
    InitParams initParams;
    double simulationTime;

public:
    Comet(const InitParams& initParams, const QColor& color = QColor(200, 230, 255));
    ~Comet() = default;

    void calculateOrbitParams(double centralObjectMass);
    void calculateOrbitalPeriod(double centralObjectMass) override;
    void updatePosition(double currentTime) override;

    double getSimulationTime() { return simulationTime; }
    OrbitType getOrbitType() { return orbitType; }

    void setSimulationTime(double timeSpeed) {  simulationTime += 86400 * timeSpeed; }

private:
    double solveHyperbolicKeplerEquation(double M, double e);
    double solveParabolicKeplerEquation(double M);
    double calculateTimeFromPeriapsis(double trueAnomaly, double centralMass);
    double calculateTrueAnomalyFromPosition(const QVector2D& position,
                                            const QVector2D& velocity,
                                            double centralMass);

    double calculateEllipticalTime(double trueAnomaly, double centralMass);
    double calculateParabolicTime(double trueAnomaly, double centralMass);
    double calculateHyperbolicTime(double trueAnomaly, double centralMass);
};

#endif // SPACEOBJECTS_H
