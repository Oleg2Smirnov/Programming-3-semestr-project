#include "CliParser.hpp"
#include "Renderer.hpp"
#include "Simulation.hpp"
#include "raylib.h"
#include <exception>
#include <filesystem>
#include <iostream>

int main(int argc, char* argv[]) {
    try {
        bool shouldExit = false;
        SimulationConfig config = CliParser::parse(argc, argv, shouldExit);
        if (shouldExit) return 0;

        Simulation sim(config);
        Renderer renderer(1360, 780);

        InitWindow(1360, 780, "Gravity Assist Simulation - 3-Body Problem");
        SetTargetFPS(60);

        bool paused = false;
        bool exported = false;
        int speedMultiplier = 5;

        while (!WindowShouldClose()) {
            if (IsKeyPressed(KEY_SPACE)) paused = !paused;
            if (IsKeyPressed(KEY_R)) {
                sim.reset();
                exported = false;
            }
            if (IsKeyPressed(KEY_ONE)) speedMultiplier = 1;
            if (IsKeyPressed(KEY_TWO)) speedMultiplier = 5;
            if (IsKeyPressed(KEY_THREE)) speedMultiplier = 20;

            renderer.updateCamera(sim);

            if (!paused && !sim.isCrashed() && !sim.isFinished()) {
                for (int i = 0; i < speedMultiplier; ++i) {
                    sim.step();
                }
            }

            if (IsKeyPressed(KEY_S) || ((sim.isFinished() || sim.isCrashed()) && !exported)) {
                #ifdef PROJECT_ROOT_DIR
                std::string outDir = std::string(PROJECT_ROOT_DIR) + "/output/" + sim.getPlanet().name;
                #else
                std::string outDir = "output/" + sim.getPlanet().name;
                #endif
                sim.exportManeuverData(outDir);
                renderer.saveAllPlots(sim, outDir);
                exported = true;
                std::cout << "[Saved] Files exported to: " << outDir << "\n";
            }



            renderer.draw(sim, config, paused, speedMultiplier);
        }

        CloseWindow();
    } catch (const std::exception& ex) {
        std::cerr << "Fatal Error: " << ex.what() << "\n";
        return 1;
    }
    return 0;
}
