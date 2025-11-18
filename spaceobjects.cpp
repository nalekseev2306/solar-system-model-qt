#include "spaceobjects.h"
#include <cmath>
#include <QDebug>


// SpaceObject
SpaceObject::SpaceObject(const std::string& name, double mass,
                         double radius, const QColor& color):
    name(name), mass(mass), radius(radius), color(color) {}


// OrbitalObject
OrbitalObject::OrbitalObject(const std::string& name, double mass,
                             double radius, double sma, double eccent,
                             double argOfPeri, const QColor& color):
    SpaceObject(name, mass, radius, color), semiMajorAxis(sma),
    eccentricity(eccent), argumentOfPeriapsis(argOfPeri) {}

double OrbitalObject::solveKeplerEquation(double M, double e)
{
    double E = M;
    for (int i = 0; i < 10; i++) {
        double delta = E - e * sin(E) - M;
        if (fabs(delta) < 1e-8) break;
        E = E - delta / (1 - e * cos(E));
    }
    return E;
}

QVector2D OrbitalObject::calculatePositionFromTrueAnomaly(double trueAnomaly)
{
    double r = semiMajorAxis * (1 - eccentricity * eccentricity) /
               (1 + eccentricity * cos(trueAnomaly));
    return QVector2D(r * cos(trueAnomaly), r * sin(trueAnomaly));
}

QVector2D OrbitalObject::applyOrbitalTransformations(QVector2D& orbitPlanePos)
{
    double cosArg = cos(argumentOfPeriapsis);
    double sinArg = sin(argumentOfPeriapsis);
    return QVector2D(
        orbitPlanePos.x() * cosArg - orbitPlanePos.y() * sinArg,
        orbitPlanePos.x() * sinArg + orbitPlanePos.y() * cosArg
        );
}

void OrbitalObject::updatePosition(double currentTime)
{
    // if (position.isNull())
    // {
    //     setPosition(0, 0);
    // }

    double meanMotion = 2 * M_PI / orbitalPeriod;
    double meanAnomaly = meanMotion * currentTime;
    double eccentricAnomaly = solveKeplerEquation(meanAnomaly, eccentricity);

    double trueAnomaly = 2 * atan(sqrt((1 + eccentricity) /
                        (1 - eccentricity)) * tan(eccentricAnomaly / 2));
    if (trueAnomaly < 0) trueAnomaly += 2 * M_PI;

    QVector2D orbitPlanePos = calculatePositionFromTrueAnomaly(trueAnomaly);
    position = applyOrbitalTransformations(orbitPlanePos);
}

void OrbitalObject::calculateOrbitalPeriod(double centralObjectMass)
{
    const double G = 6.67430e-11;
    orbitalPeriod = 2 * M_PI * sqrt(pow(semiMajorAxis, 3) /
                        (G * centralObjectMass));
}


// Star
Star::Star(const std::string& name, double mass,
           double radius, const QColor& color):
    SpaceObject(name, mass, radius, color),
    coronaRadius(radius * 2.0), coronaColor(color)
{
    this->setPosition(0, 0);
}


// Planet
Planet::Planet(const std::string& name, double mass, double radius,
               double sma, double eccent, double argOfPeri, const QColor& color):
    OrbitalObject(name, mass, radius, sma, eccent, argOfPeri, color),
    ringRadius(0.0) {}

void Planet::addSatellite(std::shared_ptr<Satellite> satellite)
{
    satellites.push_back(satellite);
}

void Planet::removeSatellite(std::shared_ptr<Satellite> satellite)
{
    auto it = std::find(satellites.begin(), satellites.end(), satellite);
    if (it != satellites.end())
    {
        satellites.erase(it);
    }
}


// Satellite
Satellite::Satellite(std::shared_ptr<Planet> parentPlanet, const std::string& name,
              double mass, double radius, double sma, double eccent,
              const QColor& color):
    OrbitalObject(name, mass, radius, sma, eccent, 0.0, color),
    parentPlanet(parentPlanet) {}

void Satellite::updatePosition(double currentTime)
{
    auto planet = parentPlanet.lock();
    if (!planet) return ;

    OrbitalObject::updatePosition(currentTime);

    position = position + planet->getPosition();
}

void Satellite::calculateOrbitalPeriod(double centralObjectMass)
{
    const double G = 6.67430e-11;
    orbitalPeriod = 2 * M_PI * sqrt(pow(semiMajorAxis, 3) /
                        (G * (centralObjectMass + mass)));
}
