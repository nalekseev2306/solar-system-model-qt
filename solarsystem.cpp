#include "solarsystem.h"
#include "spaceobjects.h"


// SolarSystem
SolarSystem::SolarSystem(): sun(nullptr)
{
    fabric = std::make_shared<SolarSystemFabric>();
}

void SolarSystem::initialize(bool includeSatellites)
{
    sun = fabric->createSun();
    double sunMass = sun->getMass();

    for (const auto& planetName: fabric->getAvailablePlanets())
    {
        auto planet = fabric->createPlanet(planetName);

        planet->calculateOrbitalPeriod(sunMass);
        planets.push_back(planet);

        if (includeSatellites)
        {
            fabric->createSatellitesForPlanet(planet);
        }
    }
}

void SolarSystem::addComet(const std::string& name)
{
    for (const auto& comet: activeComets)
    {
        if (comet->getName() == name)
        {
            return ;
        }
    }

    auto comet = fabric->createComet(name);
    if (comet)
    {
        comet->calculateOrbitParams(sun->getMass());
        activeComets.push_back(comet);
    }
}

void SolarSystem::addComet(const Comet::InitParams& params,
                                 const QColor& color)
{
    auto comet = fabric->createComet(params, color);
    if (comet)
    {
        comet->calculateOrbitParams(sun->getMass());
        activeComets.push_back(comet);
    }
}

void SolarSystem::removeComet()
{
    activeComets.pop_back();
}

void SolarSystem::clearComets()
{
    while (!activeComets.empty())
    {
        removeComet();
    }
}


// SolarSystemFabric
const std::unordered_map<std::string, SolarSystemFabric::OrbitalObjectData>
SolarSystemFabric::planetData = {
    {"Меркурий", {"Меркурий", 3.301e23, 2.439e6, 5.791e10, 0.2056, 0.5088,
                 QColor(169, 169, 169)}},

    {"Венера", {"Венера", 4.867e24, 6.052e6, 1.082e11, 0.0067, 0.9574,
               QColor(255, 255, 200)}},

    {"Земля", {"Земля", 5.972e24, 6.371e6, 1.496e11, 0.0167, 1.7969,
               QColor(100, 149, 237)}},

    {"Марс", {"Марс", 6.417e23, 3.389e6, 2.279e11, 0.0935, 5.000,
              QColor(255, 100, 100)}},

    {"Юпитер", {"Юпитер", 1.898e27, 6.991e7, 7.786e11, 0.0489, 4.798,
                 QColor(255, 165, 0)}},

    {"Сатурн", {"Сатурн", 5.683e26, 5.8232e7, 1.433e12, 0.0565, 5.8646,
                QColor(255, 215, 0)}},

    {"Уран", {"Уран", 8.681e25, 2.5362e7, 2.877e12, 0.0457, 1.6929,
                QColor(173, 216, 230)}},

    {"Нептун", {"Нептун", 1.024e26, 2.4622e7, 4.503e12, 0.0113, 4.6363,
                 QColor(65, 105, 225)}}
};

const std::unordered_map<std::string, std::vector<SolarSystemFabric::OrbitalObjectData>>
SolarSystemFabric::satelliteData = {
    {"Земля",
        {{"Луна", 7.342e22, 1.737e6, 3.844e8, 0.0549, 0.0, QColor(200, 200, 200)}}
    },

    {"Марс",
        {{"Фобос", 1.065e16, 1.127e4, 9.377e6, 0.0151, 0.0, QColor(150, 150, 150)},
        {"Деймос", 1.476e15, 6.2e3, 2.346e7, 0.0002, 0.0, QColor(180, 180, 180)}}
    },

    {"Юпитер",
        {{"Ио", 8.9319e22, 1.8216e6, 4.217e8, 0.0041, 0.0, QColor(255, 200, 100)},
        {"Европа", 4.7998e22, 1.5608e6, 6.709e8, 0.0094, 0.0, QColor(220, 220, 255)},
        {"Ганимед", 1.4819e23, 2.6312e6, 1.070e9, 0.0013, 0.0, QColor(180, 180, 200)},
        {"Каллисто", 1.0759e23, 2.4103e6, 1.883e9, 0.0074, 0.0, QColor(150, 150, 170)},
        // {"Метида", 3.6e16, 2.1e4, 1.28e8, 0.0002, 0.0, QColor(200, 150, 100)}
        }
    },

    {"Сатурн",
        {{"Титан", 1.3452e23, 2.5747e6, 1.221e9, 0.0288, 0.0, QColor(210, 180, 140)}}
    },

    {"Уран",
        {{"Титания", 3.527e21, 7.885e5, 4.363e8, 0.0011, 0.0, QColor(180, 200, 220)},
        {"Оберон", 3.014e21, 7.614e5, 5.835e8, 0.0014, 0.0, QColor(170, 190, 210)},
        {"Умбриэль", 1.172e21, 5.847e5, 2.660e8, 0.0039, 0.0, QColor(120, 120, 140)},
        {"Ариэль", 1.353e21, 5.789e5, 1.91e8, 0.0012, 0.0, QColor(200, 210, 220)},
        {"Миранда", 6.59e19, 2.358e5, 1.299e8, 0.0013, 0.0, QColor(190, 200, 210)}}
    },

    {"Нептун",
        {{"Тритон", 2.139e22, 1.3534e6, 3.547e8, 1.6e-5, 0.0, QColor(200, 210, 220)},
        {"Протей", 5.0e19, 2.1e5, 1.176e8, 0.0004, 0.0, QColor(100, 100, 120)},
        {"Нереида", 3.1e19, 1.7e5, 5.5134e9, 0.7512, 0.0, QColor(150, 150, 170)}}
    }
};

const std::unordered_map<std::string, SolarSystemFabric::CometData> SolarSystemFabric::cometData = {
    // {"Halley", {"Halley", 2.2e14, 5500, QVector2D(2.7e12, 0),
    //             QVector2D(0, 30000), Qt::white}},
    // {"Hale-Bopp", {"Hale-Bopp", 1e15, 12000, QVector2D(3.6e12, 5e11),
    //                QVector2D(-15000, 25000), QColor(200, 230, 255)}},
    // {"Hyperbolic", {"Hyperbolic Comet", 5e13, 4000, QVector2D(5e12, 0),
    //                 QVector2D(0, 80000), QColor(180, 220, 255)}},
    // {"Parabolic", {"Parabolic Comet", 3e14, 7000, QVector2D(4e12, 0),
    //                QVector2D(0, 45000), QColor(200, 255, 200)}},
    // {"GreatComet", {"Great Comet", 1.5e15, 15000, QVector2D(6e12, 1e12),
    //                 QVector2D(-20000, 30000), QColor(255, 220, 180)}},
    {"Энке", {"Энке", 1.2e13, 2400, QVector2D(6.15e11, 0),
               QVector2D(0, -7800), QColor(150, 200, 255)}}
};

std::shared_ptr<Star> SolarSystemFabric::createStar(const OrbitalObjectData& data)
{
    return std::make_shared<Star>(data.name, data.mass, data.radius, data.color);
}

std::shared_ptr<Planet> SolarSystemFabric::createPlanet(const OrbitalObjectData& data)
{
    auto planet = std::make_shared<Planet>(data.name, data.mass, data.radius,
                                           data.sma, data.eccent, data.argOfPeri,
                                           data.color);

    // РЕАЛИЗАЦИЯ КОЛЕЦ ПОКА ПОД ВОПРОСОМ
    // if (data.name == "Сатурн")
    // {
    //     planet->setRingRadius(planet->getRadius() * 2.0);
    // }
    // else if (data.name == "Уран")
    // {
    //     planet->setRingRadius(planet->getRadius() * 1.5);
    // }

    return planet;
}

std::shared_ptr<Satellite> SolarSystemFabric::createSatellite(const OrbitalObjectData& data,
                                                              std::shared_ptr<Planet> parentPlanet)
{
    auto satellite = std::make_shared<Satellite>(parentPlanet, data.name, data.mass,
                                                 data.radius, data.sma, data.eccent, data.color);

    parentPlanet->addSatellite(satellite);
    satellite->calculateOrbitalPeriod(parentPlanet->getMass());

    return satellite;
}

std::shared_ptr<Comet> SolarSystemFabric::createComet(const CometData& data)
{
    Comet::InitParams params;
    params.name = data.name;
    params.mass = data.mass;
    params.radius = data.radius;
    params.position = data.position;
    params.velocity = data.velocity;
    return std::make_shared<Comet>(params, data.color);
}

std::shared_ptr<Comet> SolarSystemFabric::createComet(const std::string& name)
{
    auto it = cometData.find(name);
    if (it != cometData.end()) {
        const auto& data = it->second;

        return createComet(data);
    }
    return nullptr;
}

std::shared_ptr<Comet> SolarSystemFabric::createComet(const Comet::InitParams& params,
                                                            const QColor& color)
{
    return std::make_shared<Comet>(params, color);
}

std::shared_ptr<Star> SolarSystemFabric::createSun()
{
    return createStar({"Солнце", 1.989e30, 6.957e8, 0, 0, 0, QColor(255, 255, 0)});
}

std::shared_ptr<Planet> SolarSystemFabric::createPlanet(const std::string& name)
{
    auto it = planetData.find(name);
    return createPlanet(it->second);
}

void SolarSystemFabric::createSatellitesForPlanet(std::shared_ptr<Planet> planet)
{
    auto it = satelliteData.find(planet->getName());
    if (it != satelliteData.end())
    {
        for (const auto& data: it->second)
        {
            createSatellite(data, planet);
        }
    }
}

std::vector<std::string> SolarSystemFabric::getAvailablePlanets()
{
    std::vector<std::string> planets;
    for (const auto& pair: planetData)
    {
        planets.push_back(pair.first);
    }
    return planets;
}

std::vector<std::string> SolarSystemFabric::getAvailableComets()
{
    std::vector<std::string> comets;
    for (const auto& pair : cometData)
    {
        comets.push_back(pair.first);
    }
    return comets;
}
