#ifndef SOLARSYSTEM_H
#define SOLARSYSTEM_H

#include "spaceobjects.h"
#include <unordered_map>

class SolarSystemFabric;

class SolarSystem
{
private:
    std::shared_ptr<SolarSystemFabric> fabric;
    std::shared_ptr<Star> sun;
    std::vector<std::shared_ptr<Planet>> planets;
    std::vector<std::shared_ptr<Comet>> activeComets;

public:
    SolarSystem();
    ~SolarSystem() = default;

    void initialize(bool includeSatellites = true);
    void addComet(const std::string& name); // тест
    void addComet(const Comet::InitParams& params,
                        const QColor& color = QColor(200, 230, 255));
    void removeComet();
    void clearComets();

    std::shared_ptr<Star> getSun() { return sun; }
    std::vector<std::shared_ptr<Planet>> getPlanets() { return planets; }
    std::vector<std::shared_ptr<Comet>> getComets() { return activeComets; }
};


class SolarSystemFabric
{
private:
    struct OrbitalObjectData
    {
        std::string name;
        double mass;
        double radius;
        double sma;
        double eccent;
        double argOfPeri;
        QColor color;
    };

    struct CometData
    {
        std::string name;
        double mass;
        double radius;
        QVector2D position;
        QVector2D velocity;
        QColor color;
    };

    static const std::unordered_map<std::string, OrbitalObjectData> planetData;
    static const std::unordered_map<std::string, std::vector<OrbitalObjectData>> satelliteData;

    static const std::unordered_map<std::string, CometData> cometData; // для теста, остальные даныне сами моделируем

    std::shared_ptr<Star> createStar(const OrbitalObjectData& data);
    std::shared_ptr<Planet> createPlanet(const OrbitalObjectData& data);
    std::shared_ptr<Satellite> createSatellite(const OrbitalObjectData& data,
                                               std::shared_ptr<Planet> parentPlanet);
    std::shared_ptr<Comet> createComet(const CometData& data);

public:
    SolarSystemFabric() = default;
    ~SolarSystemFabric() = default;

    std::shared_ptr<Star> createSun();
    std::shared_ptr<Planet> createPlanet(const std::string& name);
    void createSatellitesForPlanet(std::shared_ptr<Planet> planet);

    std::shared_ptr<Comet> createComet(const std::string& name); // Создание кометы по имени для теста
    std::shared_ptr<Comet> createComet(const Comet::InitParams& params,
                                             const QColor& color = QColor(200, 230, 255));

    std::vector<std::string> getAvailablePlanets();
    std::vector<std::string> getAvailableComets(); // для теста
};

#endif // SOLARSYSTEM_H
