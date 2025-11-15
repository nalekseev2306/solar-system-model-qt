#include "solarsystem.h"
#include "spaceobjects.h"


// SolarSystem
SolarSystem::SolarSystem(): sun(nullptr) {}

void SolarSystem::initialize(bool includeSatellites)
{
    SolarSystemFabric fabric;

    sun = fabric.createSun();
    double sunMass = sun->getMass();

    for (const auto& planetName: fabric.getAvailablePlanets())
    {
        auto planet = fabric.createPlanet(planetName);

        planet->calculateOrbitalPeriod(sunMass);
        planet->updatePosition(0);
        planets.push_back(planet);

        if(includeSatellites)
        {
            fabric.createSatellitesForPlanet(planet);
        }
    }
}


// SolarSystemFabric
const std::unordered_map<std::string, SolarSystemFabric::OrbitalObjectData>
SolarSystemFabric::planetData = {
    {"Mercury", {"Mercury", 3.301e23, 2.439e6, 5.791e10, 0.2056, 0.5088,
                 QColor(169, 169, 169)}},

    {"Venus", {"Venus", 4.867e24, 6.052e6, 1.082e11, 0.0067, 0.9574,
               QColor(255, 255, 200)}},

    {"Earth", {"Earth", 5.972e24, 6.371e6, 1.496e11, 0.0167, 1.7969,
               QColor(100, 149, 237)}},

    {"Mars", {"Mars", 6.417e23, 3.389e6, 2.279e11, 0.0935, 5.000,
              QColor(255, 100, 100)}},

    {"Jupiter", {"Jupiter", 1.898e27, 6.991e7, 7.786e11, 0.0489, 4.798,
                 QColor(255, 165, 0)}},

    {"Saturn", {"Saturn", 5.683e26, 5.8232e7, 1.433e12, 0.0565, 5.8646,
                QColor(255, 215, 0)}},

    {"Uranus", {"Uranus", 8.681e25, 2.5362e7, 2.877e12, 0.0457, 1.6929,
                QColor(173, 216, 230)}},

    {"Neptune", {"Neptune", 1.024e26, 2.4622e7, 4.503e12, 0.0113, 4.6363,
                 QColor(65, 105, 225)}}
};

const std::unordered_map<std::string, std::vector<SolarSystemFabric::OrbitalObjectData>>
SolarSystemFabric::satelliteData = {
    {"Earth",
        {{"Moon", 7.342e22, 1.737e6, 3.844e8, 0.0549, 0.0, QColor(200, 200, 200)}}
    },

    {"Mars",
        {{"Phobos", 1.065e16, 1.127e4, 9.377e6, 0.0151, 0.0, QColor(150, 150, 150)},
        {"Deimos", 1.476e15, 6.2e3, 2.346e7, 0.0002, 0.0, QColor(180, 180, 180)}}
    },

    {"Jupiter",
        {{"Io", 8.9319e22, 1.8216e6, 4.217e8, 0.0041, 0.0, QColor(255, 200, 100)},
        {"Europa", 4.7998e22, 1.5608e6, 6.709e8, 0.0094, 0.0, QColor(220, 220, 255)},
        {"Ganymede", 1.4819e23, 2.6312e6, 1.070e9, 0.0013, 0.0, QColor(180, 180, 200)},
        {"Callisto", 1.0759e23, 2.4103e6, 1.883e9, 0.0074, 0.0, QColor(150, 150, 170)},
        {"Metida", 2.08e18, 8.3e4, 1.814e8, 0.0032, 0.0, QColor(200, 150, 100)}}
    },

    {"Saturn",
        {{"Titan", 1.3452e23, 2.5747e6, 1.221e9, 0.0288, 0.0, QColor(210, 180, 140)}}
    },

    {"Uranus",
        {{"Titania", 3.527e21, 7.885e5, 4.363e8, 0.0011, 0.0, QColor(180, 200, 220)},
        {"Oberon", 3.014e21, 7.614e5, 5.835e8, 0.0014, 0.0, QColor(170, 190, 210)},
        {"Umbriel", 1.275e21, 5.847e5, 2.660e8, 0.0039, 0.0, QColor(120, 120, 140)},
        {"Ariel", 1.353e21, 5.789e5, 1.909e8, 0.0012, 0.0, QColor(200, 210, 220)},
        {"Miranda", 6.59e19, 2.358e5, 1.299e8, 0.0013, 0.0, QColor(190, 200, 210)}}
    },

    {"Neptune",
        {{"Triton", 2.139e22, 1.3534e6, 3.547e8, 0.000016, 0.0, QColor(200, 210, 220)},
        {"Proteus", 5.0e19, 2.1e5, 1.176e8, 0.0005, 0.0, QColor(100, 100, 120)},
        {"Nereid", 3.1e19, 1.7e5, 5.5134e9, 0.7512, 0.0, QColor(150, 150, 170)}}
    }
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

    if (data.name == "Saturn")
    {
        planet->setRingRadius(planet->getRadius() * 2.0);
    }
    else if (data.name == "Uranus")
    {
        planet->setRingRadius(planet->getRadius() * 1.5);
    }

    return planet;
}

std::shared_ptr<Satellite> SolarSystemFabric::createSatellite(const OrbitalObjectData& data,
                                                              std::shared_ptr<Planet> parentPlanet)
{
    auto satellite = std::make_shared<Satellite>(parentPlanet, data.name, data.mass,
                                                 data.radius, data.sma, data.eccent, data.color);

    parentPlanet->addSatellite(satellite);
    satellite->calculateOrbitalPeriod(parentPlanet->getMass());
    satellite->updatePosition(0);

    return satellite;
}

std::shared_ptr<Star> SolarSystemFabric::createSun()
{
    return createStar({"Sun", 1.989e30, 6.957e8, 0, 0, 0, QColor(255, 255, 0)});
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









