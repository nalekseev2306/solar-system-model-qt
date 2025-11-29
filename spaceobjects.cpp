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
    OrbitalObject(initParams.name, 8e13, 106, 0, 0,0, color),
    initParams(initParams), simulationTime(0.0) {}

double Comet::calculateTimeFromPeriapsis(double trueAnomaly, double centralMass)
{
    const double G = 6.67430e-11;

    switch (orbitType)
    {
    case OrbitType::ELLIPTICAL:
    {
        if (semiMajorAxis <= 0 || eccentricity < 0 || eccentricity >= 1.0)
        {
            return 0.0;
        }

        double sqrtTerm = sqrt((1.0 - eccentricity) / (1.0 + eccentricity));
        double tanHalfTrueAnomaly = tan(trueAnomaly / 2.0);

        if (abs(tanHalfTrueAnomaly) > 1e10)
        {
            return 0.0;
        }

        double E = 2.0 * atan(sqrtTerm * tanHalfTrueAnomaly);
        double M = E - eccentricity * sin(E);
        double n = sqrt(G * centralMass / pow(semiMajorAxis, 3));

        if (n <= 0 || std::isnan(n) || std::isinf(n))
        {
            return 0.0;
        }

        return M / n;
    }

    case OrbitType::PARABOLIC:
    {
        double tanHalfTheta = tan(trueAnomaly / 2.0);
        if (abs(tanHalfTheta) > 1e10)
        {
            return 0.0;
        }

        double M = tanHalfTheta + pow(tanHalfTheta, 3) / 3.0;
        double h = abs(initParams.position.x() * initParams.velocity.y() -
                        initParams.position.y() * initParams.velocity.x());
        double p = (h * h) / (G * centralMass);

        if (p <= 0)
        {
            p = 1e11;
        }

        double n = sqrt(G * centralMass / pow(p, 3));
        if (n <= 0 || std::isnan(n) || std::isinf(n))
        {
            return 0.0;
        }

        return M / n;
    }

    case OrbitType::HYPERBOLIC:
    {
        if (abs(semiMajorAxis) <= 0 || eccentricity <= 1.0)
        {
            return 0.0;
        }

        double cosTrueAnomaly = std::cos(trueAnomaly);
        double numerator = eccentricity + cosTrueAnomaly;
        double denominator = 1.0 + eccentricity * cosTrueAnomaly;

        if (abs(denominator) < 1e-12)
        {
            return 0.0;
        }

        double coshH = numerator / denominator;

        if (coshH < 1.0)
        {
            coshH = 1.0;
        }

        double H = acosh(coshH);
        double M = eccentricity * sinh(H) - H;
        double absA = abs(semiMajorAxis);
        double n = sqrt(G * centralMass / pow(absA, 3));

        if (n <= 0 || std::isnan(n) || std::isinf(n))
        {
            return 0.0;
        }

        return M / n;
    }
    }

    return 0.0;
}

double Comet::calculateTrueAnomalyFromPosition(const QVector2D& position, const QVector2D& velocity, double centralMass)
{
    const double G = 6.67430e-11;

    double r = position.length();
    double v = velocity.length();
    if (r < 1e-9 || v < 1e-9)
    {
        return 0.0;
    }

    double h = std::abs(position.x() * velocity.y() - position.y() * velocity.x());
    if (h < 1e-9)
    {
        return 0.0;
    }

    double p = (h * h) / (G * centralMass);
    double cosTrueAnomaly = (p / r - 1.0) / eccentricity;
    cosTrueAnomaly = std::clamp(cosTrueAnomaly, -1.0, 1.0);

    double trueAnomaly = acos(cosTrueAnomaly);
    return trueAnomaly;
}

void Comet::calculateOrbitParams(double centralObjectMass)
{
    const double G = 6.67430e-11;
    QVector2D vecR = initParams.position;
    QVector2D vecV = initParams.velocity;

    double r = vecR.length();
    double v = vecV.length();
    // speed = v;

    double specificEnergy = (v * v) / 2.0 - (G * centralObjectMass) / r;
    if (abs(specificEnergy) < 1e-10)
    {
        semiMajorAxis = 1e20;
    }
    else
    {
        semiMajorAxis = -G * centralObjectMass / (2.0 * specificEnergy);
    }

    double h = abs(vecR.x() * vecV.y() - vecR.y() * vecV.x());

    if (h > 1e-9)
    {
        double term = 1.0 + 2.0 * specificEnergy * h * h /
                        pow(G * centralObjectMass, 2);
        eccentricity = sqrt(fmax(term, 0.0));
    }
    else
    {
        eccentricity = 1.0;
    }

    if (std::abs(eccentricity - 1.0) < 0.017)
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

    QVector2D vecE = ((v * v - G * centralObjectMass / r) * vecR -
                        (vecR * vecV) * vecV) / (G * centralObjectMass);
    argumentOfPeriapsis = atan2(vecE.y(), vecE.x());

    calculateOrbitalPeriod(centralObjectMass);

    double trueAnomaly = calculateTrueAnomalyFromPosition(vecR, vecV, centralObjectMass);
    simulationTime = calculateTimeFromPeriapsis(trueAnomaly, centralObjectMass);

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
        double h = abs(initParams.position.x() * initParams.velocity.y() -
                        initParams.position.y() * initParams.velocity.x());
        double p = (h * h) / MU;

        if (p < 1e9 || std::isnan(p) || std::isinf(p))
        {
            p = 1e11;
        }

        double meanMotion = sqrt(MU / (p * p * p));
        double M = meanMotion * currentTime;
        double trueAnomaly = solveParabolicKeplerEquation(M);
        double r = p / (1.0 + cos(trueAnomaly));

        if (r > 1e15 || std::isnan(r) || std::isinf(r))
        {
            r = 1e12;
        }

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

        QVector2D orbitPlanePos(-x, -y);
        position = OrbitalObject::applyOrbitalTransformations(orbitPlanePos);
        break;
    }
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
    double H = M > 0 ? log(2.0 * M / e + 1.8) : -log(-2.0 * M / e + 1.8);
    for (int i = 0; i < 10; i++)
    {
        double f = e * sinh(H) - H - M;
        double fp = e * cosh(H) - 1.0;
        H -= f / fp;
    }
    return H;
}
