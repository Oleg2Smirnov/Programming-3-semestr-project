#include "CliParser.hpp"
#include "Renderer.hpp"
#include "Simulation.hpp"
#include "raylib.h"
#include <exception>
#include <filesystem>
#include <iostream>

int main(int argc, char* argv[])        // принимает данные 
{
    try 
    {
        bool shouldExit = false;
        SimulationConfig config = CliParser::parse(argc, argv, shouldExit);     // структура настроек
        if (shouldExit) return 0;

        Simulation sim(config);     //создаёт движок, сразу срабатывает reset() и подбирается угол
        Renderer renderer(1360, 780);       // класс отрисовки с окном

        InitWindow(1360, 780, "Gravity Assist Simulation - 3-Body Problem");    // создаёт окно с размерами
        SetTargetFPS(60);       // кадры в секунду

        bool paused = false;
        bool exported = false;  // для сохранения файлов в конце
        int speedMultiplier = 5;        // начальная скорость

        while (!WindowShouldClose())        // цикл пока окно не закрыто
        {
            if (IsKeyPressed(KEY_SPACE)) paused = !paused;      // пауза да нет
            if (IsKeyPressed(KEY_R))        // перезапуск или нет
            {
                sim.reset();
                exported = false;
            }
            if (IsKeyPressed(KEY_ONE)) speedMultiplier = 1;     // скорости
            if (IsKeyPressed(KEY_TWO)) speedMultiplier = 5;
            if (IsKeyPressed(KEY_THREE)) speedMultiplier = 20;

            renderer.updateCamera(sim);     // колёсико мыши

            if (!paused && !sim.isCrashed() && !sim.isFinished())       // шаги если ничего не препятствует 
            {
                for (int i = 0; i < speedMultiplier; ++i) 
                {
                    sim.step();
                }
            }

            if (IsKeyPressed(KEY_S) || ((sim.isFinished() || sim.isCrashed()) && !exported))        // сохранение в случаях
            {
                #ifdef PROJECT_ROOT_DIR         // путь к папке проекта
                std::string outDir = std::string(PROJECT_ROOT_DIR) + "/output/" + sim.getPlanet().name;
                #else
                std::string outDir = "output/" + sim.getPlanet().name;
                #endif
                sim.exportManeuverData(outDir);     // создание таблицы данных
                renderer.saveAllPlots(sim, outDir);     // сохранение графиков
                exported = true;
                std::cout << "[Saved] Files exported to: " << outDir << "\n";
            }
            renderer.draw(sim, config, paused, speedMultiplier);        // рисовалка космоса и графиков на мониторе
        }

        CloseWindow();      // конец окна
    } 
    catch (const std::exception& ex)        // ошибки
    {
        std::cerr << "Fatal Error: " << ex.what() << "\n";
        return 1;
    }
    return 0;
}
