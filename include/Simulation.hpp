/*
Ќастройки запуска симул€ции, формат записываемой телеметрии и класс Simulation, отвечающий за рассчЄт орбит
*/
#pragma once
#include "Body.hpp"
#include <string>
#include <vector>

struct SimulationConfig {
    PlanetType planet = PlanetType::Jupiter;            // по умолчанию ёпитер
    double satSemiMajorAxis = 3.2;   // Ѕольша€ полуось начальной орбиты аппарата в а.е.
    double satEccentricity = 0.65;   // Ёксцентриситет начальной орбиты (0 <= e < 1)
    double targetPeriapsis = 0.025;  // ÷елевое минимальное рассто€ние до планеты в а.е.
    ManeuverType maneuver = ManeuverType::Accelerate;
    double dt = 0.0005;              // Ўаг интегрировани€ в годах
};

struct TelemetryPoint {     // кинематика объекта в каждый момент симул€ции
    double time;          // ¬рем€ от старта в годах
    double speed;         // ћодуль скорости относительно —олнца (а.е./год)
    double angleDeg;      // ”гол направлени€ скорости (градусы)
    double vr;            // –адиальна€ скорость (а.е./год)
    double vphi;          // “рансверсальна€ скорость (а.е./год)
    double distToPlanet;  // –ассто€ние до планеты (а.е.)
};
// renderer по массиву таких точек строит графики

class Simulation {
public:
    static constexpr double G = 39.47841760435743;      // 4 пи^2

    explicit Simulation(const SimulationConfig& config);

    void reset();       // сброс симул€ции - возвращает в t = 0
    void step();        // шаг симул€ции

    bool isCrashed() const { return crashed_; }     // геттер столкновени€ 
    bool isFinished() const { return finished_; }       // геттер финиша симул€ции
    double getTime() const { return time_; }            // геттер текущего времени симул€ции
    double getMinDistanceReached() const { return minDistanceReached_; }        // геттер мин рассто€ни€ между объектами
    double getClosestApproachTime() const { return closestApproachTime_; }      // геттер времени с мин рассто€нием

    const Body& getSun() const { return sun_; }     // геттеры структуры объектов
    const Body& getPlanet() const { return planet_; }
    const Body& getSatellite() const { return sat_; }
    const std::vector<TelemetryPoint>& getTelemetry() const { return telemetry_; }      // геттер массива точек

    void exportManeuverData(const std::string& folderPath = "output") const;        // метод сохранени€ данных в таблицу
    static PlanetPreset getPlanetPreset(PlanetType type);

private:
    SimulationConfig config_;       // конфигураци€ начала симмул€ции 
    Body sun_;              // состо€ни€ объектов 
    Body planet_;
    Body sat_;

    double planetOmega_ = 0.0;          // углова€ скорость планеты
    double planetInitialAngle_ = 0.0;       // начальный угол положени€ планеты на орбите 
    double time_ = 0.0;         // врем€
    double maxDuration_ = 0.0;             // максимальна€ длительность симул€ции, далее сохран€етс€
    double minDistanceReached_ = 1e9;       // рассто€ние в момент макс сближени€
    double closestApproachTime_ = 0.0;      // момент максимального сближени€
    bool crashed_ = false;          // разбилс€ или нет
    bool finished_ = false;         // завершена ли симул€ци€

    std::vector<TelemetryPoint> telemetry_;

    Vec2 computeSatAcceleration(const Vec2& satPos, double t) const;        // полное грав ускорение спутника
    Vec2 computePlanetPos(double t) const;          // полжение планеты в момент t 
    double evaluateClosestApproach(double testInitialAngle, bool& outIsBehind) const;   
    // тестовый быстрый рассчЄт: возвращает мин рассто€ние и записывает прошЄл сзади или спереди
    void findOptimalPlanetPhase();      // подбирает углы дл€ сближени€ какое требуетс€
    void recordTelemetry();         // сохранение точек дл€ графиков
};
