#ifndef SOLARSYSTEM_H
#define SOLARSYSTEM_H

#include "spaceobjects.h"
#include <unordered_map>


class SolarSystem
{
private:
    std::shared_ptr<Star> sun;
    std::vector<std::shared_ptr<Planet>> planets;

public:
    SolarSystem();
    ~SolarSystem() = default;

    void initialize(bool includeSatellites = true);

    std::shared_ptr<Star> getSun() { return sun; }
    std::vector<std::shared_ptr<Planet>> getPlanets() { return planets; }
};


class SolarSystemFabric
{
private:
    struct OrbitalObjectData {
        std::string name;
        double mass;
        double radius;
        double sma;
        double eccent;
        double argOfPeri;
        QColor color;
    };

    // Данные планет
    static const std::unordered_map<std::string, OrbitalObjectData> planetData;
    // Данные спутников по планетам
    static const std::unordered_map<std::string, std::vector<OrbitalObjectData>> satelliteData;

    std::shared_ptr<Star> createStar(const OrbitalObjectData& data);
    std::shared_ptr<Planet> createPlanet(const OrbitalObjectData& data);
    std::shared_ptr<Satellite> createSatellite(const OrbitalObjectData& data,
                                               std::shared_ptr<Planet> parentPlanet);

public:
    SolarSystemFabric() = default;
    ~SolarSystemFabric() = default;

    std::shared_ptr<Star> createSun();
    std::shared_ptr<Planet> createPlanet(const std::string& name);
    void createSatellitesForPlanet(std::shared_ptr<Planet> planet);

    std::vector<std::string> getAvailablePlanets();
};

#endif // SOLARSYSTEM_H
