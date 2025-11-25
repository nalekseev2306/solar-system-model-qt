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
    for (int i = 0; i < 10; i++)
    {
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
    double meanMotion = 2 * M_PI / orbitalPeriod;
    double meanAnomaly = meanMotion * currentTime;
    double eccentricAnomaly = solveKeplerEquation(meanAnomaly, eccentricity);

    double trueAnomaly = 2 * atan(sqrt((1 + eccentricity) /
                        (1 - eccentricity)) * tan(eccentricAnomaly / 2));
    if (trueAnomaly < 0)
    {
        trueAnomaly += 2 * M_PI;
    }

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
    OrbitalObject(name, mass, radius, sma, eccent, argOfPeri, color) {}
    // , ringRadius(0.0) {}

void Planet::addSatellite(std::shared_ptr<Satellite> satellite)
{
    satellites.push_back(satellite);
}

void Planet::removeSatellite(std::shared_ptr<Satellite> satellite)
{
    auto it = find(satellites.begin(), satellites.end(), satellite);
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

    relativePosition = position;
    position = relativePosition + planet->getPosition();
}

void Satellite::calculateOrbitalPeriod(double centralObjectMass)
{
    const double G = 6.67430e-11;
    orbitalPeriod = 2 * M_PI * sqrt(pow(semiMajorAxis, 3) /
                        (G * (centralObjectMass + mass)));
}


// Comet
Comet::Comet(InitParams initParams, const QColor& color):
    OrbitalObject(initParams.name, initParams.mass, initParams.radius,
                    0, 0, 0, color),
    initParams(initParams), simulationTime(0.0) {}

void Comet::calculateOrbitParams(double centralObjectMass)
{
    const double G = 6.67430e-11;
    QVector2D vecR = initParams.position;
    QVector2D vecV = initParams.velocity;

    double r = vecR.length();
    double v = vecV.length();
    speed = v;
    double specificEnergy = (v * v) / 2.0 - (G * centralObjectMass) / r;

    if (std::abs(specificEnergy - 1.0) < 1e-6)
    {
        orbitType = OrbitType::PARABOLIC;
        eccentricity = 1.0;
    }
    else if (specificEnergy > 0)
    {
        orbitType = OrbitType::HYPERBOLIC;
    }
    else
    {
        orbitType = OrbitType::ELLIPTICAL;
    }

    if (orbitType != OrbitType::PARABOLIC)
    {
        semiMajorAxis = -G * centralObjectMass / (2.0 * specificEnergy);
    }
    else
    {
        semiMajorAxis = 1e20;
    }

    double h = std::abs(vecR.x() * vecV.y() - vecR.y() * vecV.x());
    if (orbitType != OrbitType::PARABOLIC) {
        eccentricity = sqrt(1 + 2.0 * (specificEnergy * h * h /
                        (pow(G * centralObjectMass, 2))));
    }

    QVector2D vecE = ((v * v - G * centralObjectMass / r) * vecR -
                        (vecR * vecV) * vecV) / (G * centralObjectMass);
    argumentOfPeriapsis = atan2(vecE.y(), vecE.x());

    calculateOrbitalPeriod(centralObjectMass);
    position = initParams.position;
}

void Comet::calculateOrbitalPeriod(double centralObjectMass)
{
    const double G = 6.67430e-11;

    switch (orbitType)
    {
    case OrbitType::ELLIPTICAL:
        orbitalPeriod = 2 * M_PI * sqrt(pow(semiMajorAxis, 3) / (G * centralObjectMass));
        break;

    case OrbitType::PARABOLIC:
        orbitalPeriod = 1e20;
        break;

    case OrbitType::HYPERBOLIC:
        orbitalPeriod = 2 * M_PI * sqrt(pow(abs(semiMajorAxis), 3) / (G * centralObjectMass)) / 10.0;
        break;
    }
}

// разобраться с позицией при создании, чтобы каждая комета была независимой
void Comet::updatePosition(double currentTime)
{
    const double MU = 1.32712e20;

    switch (orbitType)
    {
    case OrbitType::ELLIPTICAL:
    {
        OrbitalObject::updatePosition(currentTime);
        break;
    }

    case OrbitType::PARABOLIC:
    {
        double p = semiMajorAxis;
        double M = sqrt(MU / (p * p * p)) * currentTime;

        double trueAnomaly = solveParabolicKeplerEquation(M);
        double r = p / (1.0 + cos(trueAnomaly));
        double x = r * cos(trueAnomaly);
        double y = r * sin(trueAnomaly);

        QVector2D orbitPlanePos(x, y);
        position = OrbitalObject::applyOrbitalTransformations(orbitPlanePos);
        break;
    }

    case OrbitType::HYPERBOLIC:
    {
        double a = semiMajorAxis;
        double e = eccentricity;
        double absA = abs(a);
        double M = sqrt(MU / (absA * absA * absA)) * currentTime;

        double H = solveHyperbolicKeplerEquation(M, e);
        double x = a * (e - cosh(H));
        double y = a * sqrt(e * e - 1.0) * sinh(H);

        QVector2D orbitPlanePos(x, y);
        position = OrbitalObject::applyOrbitalTransformations(orbitPlanePos);
        break;
    }
    }
}

double Comet::solveParabolicKeplerEquation(double M)
{
    // Решаем: tan(theta/2) + (1/3)*tan^3(theta/2) = M
    double tanHalfTheta = M;
    for (int i = 0; i < 10; i++)
    {
        double f = tanHalfTheta + (tanHalfTheta * tanHalfTheta * tanHalfTheta) / 3.0 - M;
        double fp = 1.0 + tanHalfTheta * tanHalfTheta;
        tanHalfTheta -= f / fp;
    }
    return 2.0 * atan(tanHalfTheta);
}

double Comet::solveHyperbolicKeplerEquation(double M, double e)
{
    // Решаем: e*sinh(H) - H = M
    double H = M > 0 ? log(2.0 * M / e + 1.8) : -log(-2.0 * M / e + 1.8);
    for (int i = 0; i < 10; i++)
    {
        double f = e * sinh(H) - H - M;
        double fp = e * cosh(H) - 1.0;
        H -= f / fp;
    }
    return H;
}




























