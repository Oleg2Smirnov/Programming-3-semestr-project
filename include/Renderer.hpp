/*
ќкно с космосом и графиками
*/

#pragma once
#include "Simulation.hpp"       // классы
#include "raylib.h"
#include <string>

class Renderer {
public:
    Renderer(int screenWidth, int screenHeight);        
    // ширина и высота окна
    void updateCamera(const Simulation& sim);           
    // обновление данных об объектах, а также мен€ет вид окна
    void draw(const Simulation& sim, const SimulationConfig& config, bool paused, int speedMult);
    // sim - данные о положени€х, config - написать на панели параметры, paused - состо€ние, speedMult - скорость
    void saveAllPlots(const Simulation& sim, const std::string& folderPath);
    // сохранение графиков при нажатии S или в конце симул€ции 

private:
    int width_, height_, simWidth_;     // ширина и высота окна, а также ширина окна космоса
    Vec2 camCenter_ = {0.0, 0.0};       // центр симул€ции (солнышко)
    double pxPerAU_ = 60.0;             // масштаб пиксели на а.е.
    bool followPlanet_ = false;         // слежка за планетой
    bool initScale_ = false;            // автомасштабирование после первого кадра

    Vector2 toScreen(const Vec2& p) const;      // перевод а.е. в пиксели
    void drawSpace(const Simulation& sim, bool paused, int speedMult);      
    // рисовалка космоса
    void drawPanel(const Simulation& sim, const SimulationConfig& cfg, int speedMult);      
    // рисовалка панели
    void drawPlot(Rectangle box, const TelemetryPoint* data, size_t count, bool isSpeed, const char* title, Color col);
    // рисовалка графиков
    void drawHodograph(Rectangle box, const TelemetryPoint* data, size_t count, double sphereOfInfluence); 
    // годограф с подсветкой точек внутри сферы ’илла (сферы вли€ни€ планеты)
};
