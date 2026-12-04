/*
¬екторна€ алгебра
»спользуетс€ дл€ работы с векторами скоростей, ускорений, а также радиус-векторами
*/

#pragma once
#include <cmath>

struct Vec2 {
    double x = 0.0;
    double y = 0.0;

    Vec2 operator+(const Vec2& other) const { return {x + other.x, y + other.y}; }
    Vec2 operator-(const Vec2& other) const { return {x - other.x, y - other.y}; }
    Vec2 operator*(double scalar) const { return {x * scalar, y * scalar}; }
    Vec2 operator/(double scalar) const { return {x / scalar, y / scalar}; }

    Vec2& operator+=(const Vec2& other) {
        x += other.x;
        y += other.y;
        return *this;
    }

    double lengthSq() const { return x * x + y * y; }
    double length() const { return std::sqrt(lengthSq()); }
};

inline Vec2 operator*(double scalar, const Vec2& v) {       // много где используетс€, требуетс€ inline дл€ отсутстви€ повторного определени€
    return {v.x * scalar, v.y * scalar};
}
