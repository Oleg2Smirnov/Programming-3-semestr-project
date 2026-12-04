/*
Типы объектов и данные о них
*/

#pragma once
#include "Vec2.hpp"
#include <string>
#include <vector>

enum class PlanetType {         // планеты, class делает не глобальным + удобным для использования
    Mercury,
    Venus,
    Earth,
    Mars,
    Jupiter,
    Saturn,
    Uranus,
    Neptune
};

enum class ManeuverType {
    Accelerate, // Пролёт позади планеты (разгон)
    Decelerate  // Пролёт перед планетой (торможение)
};

struct PlanetPreset {
    std::string name;
    double mass;         // масса в массах Солнца 
    double orbitRadius;  // радиус орбиты в астрономических единицах 
    double physicalRadius; // радиус планеты в а.е.
};

struct Body {
    std::string name;
    double mass = 0.0;
    double radius = 0.0;
    Vec2 pos;               // текущее положение
    Vec2 vel;               // текущая скорость
    std::vector<Vec2> trail; // история координат для следа, список положений
};
