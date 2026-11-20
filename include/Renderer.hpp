#pragma once
#include "Simulation.hpp"
#include "raylib.h"
#include <string>

class Renderer {
public:
    Renderer(int screenWidth, int screenHeight);
    void updateCamera(const Simulation& sim);
    void draw(const Simulation& sim, const SimulationConfig& config, bool paused, int speedMult);
    void saveAllPlots(const Simulation& sim, const std::string& folderPath);

private:
    int width_, height_, simWidth_;
    Vec2 camCenter_ = {0.0, 0.0};
    double pxPerAU_ = 60.0;
    bool followPlanet_ = false;
    bool initScale_ = false;

    Vector2 toScreen(const Vec2& p) const;
    void drawSpace(const Simulation& sim, bool paused, int speedMult);
    void drawPanel(const Simulation& sim, const SimulationConfig& cfg, int speedMult);
    void drawPlot(Rectangle box, const TelemetryPoint* data, size_t count, bool isSpeed, const char* title, Color col);
    void drawHodograph(Rectangle box, const TelemetryPoint* data, size_t count, double sphereOfInfluence);
};
