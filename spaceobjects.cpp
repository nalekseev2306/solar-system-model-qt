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

bool OrbitalObject::isValidNumber(double value)
{
    return !std::isnan(value) && !std::isinf(value);
}

double OrbitalObject::solveKeplerEquation(double M, double e)
{
    double E = M;
    for (int i = 0; i < 10; i++)
    {
        double delta = E - e * sin(E) - M;
        if (fabs(delta) < 1e-8) break;
        E -= delta / (1 - e * cos(E));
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
    orbitalPeriod = 2 * M_PI * sqrt(pow(semiMajorAxis, 3) /
                        (Constants::G * centralObjectMass));
}


// Star
Star::Star(const std::string& name, double mass,
           double radius, const QColor& color):
    SpaceObject(name, mass, radius, color)
{
    setPosition(0, 0);
}


// Planet
Planet::Planet(const std::string& name, double mass, double radius,
               double sma, double eccent, double argOfPeri, const QColor& color):
    OrbitalObject(name, mass, radius, sma, eccent, argOfPeri, color) {}

void Planet::addSatellite(const std::shared_ptr<Satellite>& satellite)
{
    satellites.push_back(satellite);
}

void Planet::removeSatellite(const std::shared_ptr<Satellite>& satellite)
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
    orbitalPeriod = 2 * M_PI * sqrt(pow(semiMajorAxis, 3) /
                        (Constants::G * (centralObjectMass + mass)));
}


// Comet
Comet::Comet(const InitParams& initParams, const QColor& color):
    OrbitalObject(initParams.name, 8e13, 106, 0, 0,0, color),
    initParams(initParams), simulationTime(0.0) {}

double Comet::calculateEllipticalTime(double trueAnomaly, double centralMass)
{
    double sqrtTerm = sqrt((1.0 - eccentricity) / (1.0 + eccentricity));
    double tanHalfTrueAnomaly = tan(trueAnomaly / 2.0);
    double E = 2.0 * atan(sqrtTerm * tanHalfTrueAnomaly);
    double M = E - eccentricity * sin(E);

    double n = sqrt(Constants::G * centralMass / pow(semiMajorAxis, 3));
    return isValidNumber(n) && n > 0 ? -M / n : 0.0;
}

double Comet::calculateParabolicTime(double trueAnomaly, double centralMass)
{
    double tanHalfTheta = tan(trueAnomaly / 2.0);
    if (fabs(tanHalfTheta) > 1e10) return 0.0;

    double M = tanHalfTheta + pow(tanHalfTheta, 3) / 3.0;
    double h = abs(initParams.position.x() * initParams.velocity.y() -
                   initParams.position.y() * initParams.velocity.x());
    double p = (h * h) / (Constants::G * centralMass);

    if (p <= 0) p = 1e11;

    double n = sqrt(Constants::G * centralMass / pow(p, 3));
    return isValidNumber(n) && n > 0 ? -M / n : 0.0;
}

double Comet::calculateHyperbolicTime(double trueAnomaly, double centralMass)
{
    double cosTrueAnomaly = cos(trueAnomaly);

    double coshH = (eccentricity + cosTrueAnomaly) /
                    (1.0 + eccentricity * cosTrueAnomaly);
    if (coshH < 1.0) coshH = 1.0;

    double H = acosh(coshH);
    double M = eccentricity * sinh(H) - H;
    double absA = abs(semiMajorAxis);

    double n = sqrt(Constants::G * centralMass / pow(absA, 3));
    return isValidNumber(n) && n > 0 ? -M / n : 0.0;
}

double Comet::calculateTimeFromPeriapsis(double trueAnomaly, double centralMass)
{
    switch (orbitType)
    {
    case OrbitType::ELLIPTICAL:
        return calculateEllipticalTime(trueAnomaly, centralMass);

    case OrbitType::PARABOLIC:
        return calculateParabolicTime(trueAnomaly, centralMass);

    case OrbitType::HYPERBOLIC:
        return calculateHyperbolicTime(trueAnomaly, centralMass);
    }
    return 0.0;
}

double Comet::calculateTrueAnomalyFromPosition(const QVector2D& position, const QVector2D& velocity, double centralMass)
{
    double r = position.length();

    double h = abs(position.x() * velocity.y() - position.y() * velocity.x());
    if (h < 1e-9) return 0.0;

    double p = (h * h) / (Constants::G * centralMass);
    double cosTrueAnomaly = (p / r - 1.0) / eccentricity;
    cosTrueAnomaly = std::clamp(cosTrueAnomaly, -1.0, 1.0);

    return acos(cosTrueAnomaly);
}

void Comet::calculateOrbitParams(double centralObjectMass)
{
    QVector2D vecR = initParams.position;
    QVector2D vecV = initParams.velocity;

    double r = vecR.length();
    double v = vecV.length();

    double specificEnergy = (v * v) / 2.0 - (Constants::G * centralObjectMass) / r;
    if (abs(specificEnergy) < 1e-10)
    {
        semiMajorAxis = 1e20;
    }
    else
    {
        semiMajorAxis = -Constants::G * centralObjectMass /
                            (2.0 * specificEnergy);
    }

    double h = fabs(vecR.x() * vecV.y() - vecR.y() * vecV.x());

    if (h > 1e-9)
    {
        double term = 1.0 + 2.0 * specificEnergy * h * h /
                        pow(Constants::G * centralObjectMass, 2);
        eccentricity = sqrt(fmax(term, 0.0));
    }
    else
    {
        eccentricity = 1.0;
    }

    if (fabs(eccentricity - 1.0) < 0.026)
    {
        orbitType = OrbitType::PARABOLIC;
        eccentricity = 1.0;
        semiMajorAxis = 1e20;
    }
    else if (eccentricity < 1.0)
    {
        orbitType = OrbitType::ELLIPTICAL;
    }
    else
    {
        orbitType = OrbitType::HYPERBOLIC;
    }

    QVector2D vecE = ((v * v - Constants::G * centralObjectMass / r) * vecR -
                        (vecR * vecV) * vecV) / (Constants::G * centralObjectMass);
    argumentOfPeriapsis = atan2(vecE.y(), vecE.x());

    calculateOrbitalPeriod(centralObjectMass);

    double trueAnomaly = calculateTrueAnomalyFromPosition(vecR, vecV, centralObjectMass);
    simulationTime = calculateTimeFromPeriapsis(trueAnomaly, centralObjectMass);
    simulationTime = std::clamp(simulationTime, -5e9, 5e9);

    position = initParams.position;
}

void Comet::calculateOrbitalPeriod(double centralObjectMass)
{
    switch (orbitType)
    {
    case OrbitType::ELLIPTICAL:
        orbitalPeriod = 2 * M_PI * sqrt(pow(semiMajorAxis, 3) /
                            (Constants::G * centralObjectMass));
        break;

    case OrbitType::PARABOLIC:
        orbitalPeriod = 1e20;
        break;

    case OrbitType::HYPERBOLIC:
        orbitalPeriod = 2 * M_PI * sqrt(pow(abs(semiMajorAxis), 3) /
                            (Constants::G * centralObjectMass)) / 10.0;
        break;
    }
}

double Comet::solveParabolicKeplerEquation(double M)
{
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
    double H = M;
    for (int i = 0; i < 10; i++)
    {
        double f = e * sinh(H) - H - M;
        double fp = e * cosh(H) - 1.0;
        H -= f / fp;
    }
    return H;
}

void Comet::updatePosition(double currentTime)
{
    switch (orbitType)
    {
    case OrbitType::ELLIPTICAL:
    {
        OrbitalObject::updatePosition(currentTime);
        break;
    }

    case OrbitType::PARABOLIC:
    {
        double h = abs(initParams.position.x() * initParams.velocity.y() -
                        initParams.position.y() * initParams.velocity.x());
        double p = (h * h) / Constants::MU;

        if (p < 1e9 || !isValidNumber(p)) p = 1e11;

        double meanMotion = sqrt(Constants::MU / (p * p * p));
        double M = meanMotion * currentTime;
        double trueAnomaly = solveParabolicKeplerEquation(M);
        double r = p / (1.0 + cos(trueAnomaly));

        if (!isValidNumber(r) || r > 1e15) r = 1e12;

        QVector2D orbitPlanePos(r * cos(trueAnomaly), r * sin(trueAnomaly));
        position = OrbitalObject::applyOrbitalTransformations(orbitPlanePos);
        break;
    }

    case OrbitType::HYPERBOLIC:
    {
        double a = semiMajorAxis;
        double e = eccentricity;
        double absA = abs(a);

        double M = sqrt(Constants::MU / (absA * absA * absA)) * currentTime;
        double H = solveHyperbolicKeplerEquation(M, e);

        double x = -a * (e - cosh(H));
        double y = -a * sqrt(e * e - 1.0) * sinh(H);

        QVector2D orbitPlanePos(x, y);
        position = applyOrbitalTransformations(orbitPlanePos);
        break;
    }
    }
}
