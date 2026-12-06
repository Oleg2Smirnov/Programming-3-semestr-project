/*
Создание симуляции
*/

#include "Simulation.hpp"
#include <algorithm>
#include <cmath>
#include <filesystem>  // для строчки в конце std::filesystem::create_directories(folderPath); - создания папки
#include <fstream>
#include <iomanip>
#include <stdexcept>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

PlanetPreset Simulation::getPlanetPreset(PlanetType type)   // какая выбрана планета
{
    switch (type) 
    {
        case PlanetType::Mercury:
            return {"Mercury", 1.660e-7, 0.387, 1.631e-5};
        case PlanetType::Venus:
            return {"Venus", 2.447e-6, 0.723, 4.045e-5};
        case PlanetType::Earth:
            return {"Earth", 3.003e-6, 1.000, 4.263e-5};
        case PlanetType::Mars:
            return {"Mars", 3.227e-7, 1.524, 2.266e-5};
        case PlanetType::Jupiter:
            return {"Jupiter", 9.545e-4, 5.204, 4.778e-4};
        case PlanetType::Saturn:
            return {"Saturn", 2.858e-4, 9.582, 4.028e-4};
        case PlanetType::Uranus:
            return {"Uranus", 4.366e-5, 19.218, 1.708e-4};
        case PlanetType::Neptune:
            return {"Neptune", 5.151e-5, 30.110, 1.655e-4};
        default:
            return {"Jupiter", 9.545e-4, 5.204, 4.778e-4};
    }
}

Simulation::Simulation(const SimulationConfig& config) : config_(config)    // сохранение настроек
{
    reset();
}

void Simulation::reset()        // обнуление симуляции
{
    time_ = 0.0;            // сброс состояния и счётчиков
    crashed_ = false;
    finished_ = false;
    minDistanceReached_ = 1e9;
    closestApproachTime_ = 0.0;
    telemetry_.clear();

    sun_ = {"Sun", 1.0, 0.00465, {0.0, 0.0}, {0.0, 0.0}, {}};       // ставим солнце

    PlanetPreset preset = getPlanetPreset(config_.planet);      // ставим планету
    planet_.name = preset.name;
    planet_.mass = preset.mass;
    planet_.radius = preset.physicalRadius;
    planet_.trail.clear();          // очищаем её след
    planetOmega_ = std::sqrt(G * sun_.mass / std::pow(preset.orbitRadius, 3));

    double a = config_.satSemiMajorAxis;        // параметры орбиты спутника
    double e = config_.satEccentricity;
    double rPeri = a * (1.0 - e);
    double rApo = a * (1.0 + e);

    if (rApo <= preset.orbitRadius * 1.05)      // гарантия того что спутник долетит до планеты
    {
        rApo = preset.orbitRadius * 1.25;
        a = 0.5 * (rPeri + rApo);
        e = (rApo - rPeri) / (rApo + rPeri);
        config_.satSemiMajorAxis = a;
        config_.satEccentricity = e;
    }

    double orbitalPeriod = std::sqrt(std::pow(a, 3));
    maxDuration_ = orbitalPeriod * 1.1;         // время симуляции

    findOptimalPlanetPhase();       // алгоритм прицеливания для подлёта как надо, далее начаьные положения известны

    planet_.pos = computePlanetPos(0.0);        
    double vPlanet = planetOmega_ * preset.orbitRadius;
    planet_.vel = {-vPlanet * std::sin(planetInitialAngle_), vPlanet * std::cos(planetInitialAngle_)};
    planet_.trail.push_back(planet_.pos);       // добавление точки

    double vPeri = std::sqrt(G * sun_.mass * (2.0 / rPeri - 1.0 / a));
    sat_ = {"Spacecraft", 0.0, 1e-7, {rPeri, 0.0}, {0.0, vPeri}, {}};
    sat_.trail.push_back(sat_.pos);     // добавление точки

    recordTelemetry();  // запись первой точки в телеметрию
}

Vec2 Simulation::computePlanetPos(double t) const 
{
    double r = getPlanetPreset(config_.planet).orbitRadius;     // достаёт радиус орбиты планеты
    double angle = planetInitialAngle_ + planetOmega_ * t;      // угол
    return {r * std::cos(angle), r * std::sin(angle)};          // возвращает координаты
}

Vec2 Simulation::computeSatAcceleration(const Vec2& satPos, double t) const         // ускорение на спутник
{
    Vec2 rSun = sun_.pos - satPos;
    double distSun = rSun.length();
    Vec2 accSun = (G * sun_.mass / (distSun * distSun * distSun)) * rSun;       // от солнца

    Vec2 pPos = computePlanetPos(t);
    Vec2 rPlanet = pPos - satPos;
    double distPlanet = rPlanet.length();
    Vec2 accPlanet = (G * planet_.mass / (distPlanet * distPlanet * distPlanet)) * rPlanet;     // от планеты

    return accSun + accPlanet;
}

double Simulation::evaluateClosestApproach(double testInitialAngle, bool& outIsBehind) const    // оценка полёта, прогон пробный
{
    PlanetPreset preset = getPlanetPreset(config_.planet);
    double a = config_.satSemiMajorAxis;
    double e = config_.satEccentricity;
    double rPeri = a * (1.0 - e);
    double vPeri = std::sqrt(G * sun_.mass * (2.0 / rPeri - 1.0 / a));

    Vec2 pos = {rPeri, 0.0};
    Vec2 vel = {0.0, vPeri};
    double minDist = 1e9;
    outIsBehind = true;             // тут были всякие параметры планеты, кинематика

    double t = 0.0;
    while (t < maxDuration_) 
    {
        double angle = testInitialAngle + planetOmega_ * t;
        Vec2 pPos = {preset.orbitRadius * std::cos(angle), preset.orbitRadius * std::sin(angle)};       // координаты планеты
        Vec2 diff = pos - pPos;     // вектор от планеты к спутнику
        double d = diff.length();       // расстояние между объектами

        double curDt = (d < 0.05) ? (config_.dt * 0.02) : ((d < 0.4) ? (config_.dt * 0.25) : (config_.dt * 2.0));       
        // адаптивный шаг времени, просчёт орбиты

        if (d < minDist) 
        {
            minDist = d;
            Vec2 pVelDir = {-std::sin(angle), std::cos(angle)};
            outIsBehind = ((diff.x * pVelDir.x + diff.y * pVelDir.y) < 0.0);    // скалярное произведение, при <0 сзади -> разгон
        }

        auto accel = [&](const Vec2& p, double timeVal)     // лямбда функция с возможностью просмотра локальных переменных благодаря [&]
        {
            Vec2 rs = sun_.pos - p;     // вектор от Солнца
            double ds = rs.length();
            double ang = testInitialAngle + planetOmega_ * timeVal;
            Vec2 pp = {preset.orbitRadius * std::cos(ang), preset.orbitRadius * std::sin(ang)};
            Vec2 rp = pp - p;       // вектор от планеты
            double dp = rp.length();
            return (G * sun_.mass / (ds * ds * ds)) * rs + (G * planet_.mass / (dp * dp * dp)) * rp;    // суммарное ускорение
        };  
        // computeSatAcceleration использовать было нельзя, тк тут тестовый угол а не реальный
        // computeSatAcceleration использует стартовый угол планеты, поле класса, а тестовый угол подбирается, много разных надо

        Vec2 k1v = accel(pos, t);               // интегрирование методом Рунге-Кутты 4 порядка
        Vec2 k1x = vel;
        Vec2 k2v = accel(pos + 0.5 * curDt * k1x, t + 0.5 * curDt);
        Vec2 k2x = vel + 0.5 * curDt * k1v;
        Vec2 k3v = accel(pos + 0.5 * curDt * k2x, t + 0.5 * curDt);
        Vec2 k3x = vel + 0.5 * curDt * k2v;
        Vec2 k4v = accel(pos + curDt * k3x, t + curDt);
        Vec2 k4x = vel + curDt * k3v;

        vel += (curDt / 6.0) * (k1v + 2.0 * k2v + 2.0 * k3v + k4v);
        pos += (curDt / 6.0) * (k1x + 2.0 * k2x + 2.0 * k3x + k4x);
        t += curDt;
    }
    return minDist;
}

void Simulation::findOptimalPlanetPhase() 
{
    double bestAngle = 0.0;     // лучший угол
    double bestError = 1e9;     // разница между реальным сближением и желаемым
    bool wantBehind = (config_.maneuver == ManeuverType::Accelerate);       // сторона пролёта

    for (int i = 0; i < 360; ++i)   // грубый поиск - просчёт каждого угла
    {
        double angle = (2.0 * M_PI * i) / 360.0;
        bool isBehind = true;
        double d = evaluateClosestApproach(angle, isBehind);        // находит минимальное расстояние
        if (isBehind == wantBehind)     // если при данном угле хотим одно (например разгон), получаем другое (тормоз)
        {
            double err = std::abs(d - config_.targetPeriapsis);     // ошибка в расстоянии
            if (err < bestError) 
            {
                bestError = err;
                bestAngle = angle;
            }
        }
    }

    double step = (2.0 * M_PI) / 360.0;
    for (int iter = 0; iter < 25; ++iter) 
    {
        double left = bestAngle - step;
        double right = bestAngle + step;    // Углы в разные стороны
        bool bL = true, bR = true;
        double dL = evaluateClosestApproach(left, bL);      // расстояния
        double dR = evaluateClosestApproach(right, bR);

        double errL = (bL == wantBehind) ? std::abs(dL - config_.targetPeriapsis) : 1e9;        // рассчёт ошибок
        double errR = (bR == wantBehind) ? std::abs(dR - config_.targetPeriapsis) : 1e9;

        if (errL < bestError) { bestError = errL; bestAngle = left; }   // выбор лучшего
        if (errR < bestError) { bestError = errR; bestAngle = right; }
        step *= 0.5;        // уменьшаем шаг в два раза каждый раз для прицеливания по максимуму
    }

    planetInitialAngle_ = bestAngle;        // финальный угол
}

void Simulation::step()         // продвигает симуляцию на шаг
{
    if (crashed_ || finished_) return;      // проверка конца всего

    double distToPlanet = (sat_.pos - planet_.pos).length();        // расстояние между объектами
    int subSteps = (distToPlanet < 0.05) ? 50 : ((distToPlanet < 0.4) ? 10 : 1);        // адаптивный шаг, вблизи больше в 50 раз
    double dt = config_.dt / subSteps;      // общий шаг всегда постоянный (скорость анимации константа), но точность выше 

    for (int s = 0; s < subSteps; ++s)          // рунге-кутта для просчёта реальной траектории
    {
        Vec2 k1v = computeSatAcceleration(sat_.pos, time_);
        Vec2 k1x = sat_.vel;
        Vec2 k2v = computeSatAcceleration(sat_.pos + 0.5 * dt * k1x, time_ + 0.5 * dt);
        Vec2 k2x = sat_.vel + 0.5 * dt * k1v;
        Vec2 k3v = computeSatAcceleration(sat_.pos + 0.5 * dt * k2x, time_ + 0.5 * dt);
        Vec2 k3x = sat_.vel + 0.5 * dt * k2v;
        Vec2 k4v = computeSatAcceleration(sat_.pos + dt * k3x, time_ + dt);
        Vec2 k4x = sat_.vel + dt * k3v;

        sat_.vel += (dt / 6.0) * (k1v + 2.0 * k2v + 2.0 * k3v + k4v);
        sat_.pos += (dt / 6.0) * (k1x + 2.0 * k2x + 2.0 * k3x + k4x);
        time_ += dt;
        planet_.pos = computePlanetPos(time_);      // новая позиция планеты

        double d = (sat_.pos - planet_.pos).length();   // новое расстояния
        if (d < minDistanceReached_) 
        {
            minDistanceReached_ = d;        // замена при меньшем расстоянии минимальном
            closestApproachTime_ = time_;       // сохранение времени
        }

        if (d <= (planet_.radius + sat_.radius) || sat_.pos.length() <= (sun_.radius + sat_.radius)) 
        {
            crashed_ = true;        // конец
            break;
        }
    }

    if (sat_.trail.empty() || (sat_.pos - sat_.trail.back()).length() > 0.015)      // сохранение лишь при достаточно большом сдвиге
    {
        sat_.trail.push_back(sat_.pos);
        planet_.trail.push_back(planet_.pos);
    }

    recordTelemetry();      // сохранение в массив телеметрии

    if (!crashed_ && time_ >= maxDuration_) 
    {
        finished_ = true;       // конец
    }
}

void Simulation::recordTelemetry() 
{
    double speed = sat_.vel.length();       // модуль скорости
    double angleDeg = std::atan2(sat_.vel.y, sat_.vel.x) * (180.0 / M_PI);      // угол

    if (!telemetry_.empty())    // защита от падения в момент t=0
    {
        double prevAngle = telemetry_.back().angleDeg;      
        while (angleDeg - prevAngle > 180.0) angleDeg -= 360.0;
        while (angleDeg - prevAngle < -180.0) angleDeg += 360.0;
    }       // добавление угла без разрыва

    double r = sat_.pos.length();   // радиус вектор спутника     
    double vr = (r > 1e-9) ? (sat_.pos.x * sat_.vel.x + sat_.pos.y * sat_.vel.y) / r : 0.0;     // радиальная скорост
    double vphi = (r > 1e-9) ? (sat_.pos.x * sat_.vel.y - sat_.pos.y * sat_.vel.x) / r : 0.0;   // трансверсальная скорость
    double distToPlanet = (sat_.pos - planet_.pos).length();        // расстояние до планеты

    telemetry_.push_back({time_, speed, angleDeg, vr, vphi, distToPlanet});     // добавление в конец
}

void Simulation::exportManeuverData(const std::string& folderPath) const        // выгрузка данных
{
    std::filesystem::create_directories(folderPath);        // создание папки
    std::string filePath = folderPath + "/" + planet_.name + "_maneuver.csv";       // путь к файлу
    std::ofstream out(filePath);        //запись в файл
    if (!out.is_open()) return;     // можно ли открыть файл

    out << "time_yr,dist_to_planet_AU,speed_kms,angle_deg,vr_kms,vphi_kms\n";   // заголовки столбцов
    out << std::fixed << std::setprecision(6);      // точность 

    constexpr double K = 4.74047;       // коэф перевода скорости
    double window = 0.25;               // таблица +- 0.25 лет грав манёвра
    for (const auto& pt : telemetry_)   // точки телеметрии 
    {
        if (std::abs(pt.time - closestApproachTime_) <= window)         // проверка точки внутри или снаржи окна в 0.25 лет
        {
            out << pt.time << "," << pt.distToPlanet << ","         // вывод данных и закрытие файла
                << (pt.speed * K) << "," << pt.angleDeg << ","
                << (pt.vr * K) << "," << (pt.vphi * K) << "\n";
        }
    }
}
