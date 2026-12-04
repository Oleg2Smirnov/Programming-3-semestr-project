/*
Чтение входных данных
*/

#pragma once
#include "Simulation.hpp"       // нужно чтобы знать типы
#include <algorithm>
#include <cctype>       // перевод регистра
#include <iostream>
#include <string>

class CliParser {
public:
    static SimulationConfig parse(int argc, char* argv[], bool& outShouldExit) {        // количество слов и сами слова, help -> без симуляции
        SimulationConfig config;
        outShouldExit = false;

        for (int i = 1; i < argc; ++i) {
            std::string arg = argv[i];

            if (arg == "--help" || arg == "-h") {
                printHelp(argv[0]);
                outShouldExit = true;
                return config;
            } else if (arg == "--planet" && i + 1 < argc) {
                config.planet = parsePlanet(argv[++i]);
            } else if (arg == "--a" && i + 1 < argc) {
                config.satSemiMajorAxis = std::stod(argv[++i]);
            } else if (arg == "--e" && i + 1 < argc) {
                config.satEccentricity = std::clamp(std::stod(argv[++i]), 0.01, 0.98);
            } else if (arg == "--rp" && i + 1 < argc) {
                config.targetPeriapsis = std::max(1e-6, std::stod(argv[++i]));      // мин расстояние
            } else if (arg == "--mode" && i + 1 < argc) {
                std::string modeStr = toLower(argv[++i]);
                if (modeStr == "decel" || modeStr == "brake" || modeStr == "slow") {        // замедление
                    config.maneuver = ManeuverType::Decelerate;
                } else {
                    config.maneuver = ManeuverType::Accelerate;
                }
            }
        }
        return config;
    }

private:
    static std::string toLower(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        return s;
    }

    static PlanetType parsePlanet(const std::string& name) {
        std::string low = toLower(name);
        if (low == "mercury") return PlanetType::Mercury;
        if (low == "venus") return PlanetType::Venus;
        if (low == "earth") return PlanetType::Earth;
        if (low == "mars") return PlanetType::Mars;
        if (low == "jupiter") return PlanetType::Jupiter;
        if (low == "saturn") return PlanetType::Saturn;
        if (low == "uranus") return PlanetType::Uranus;
        if (low == "neptune") return PlanetType::Neptune;
        std::cerr << "[Warning] Unknown planet '" << name << "', defaulting to Jupiter.\n";
        return PlanetType::Jupiter;
    }

    static void printHelp(const char* progName) {
        std::cout << "Gravity Assist Simulation (3-Body Problem in Ecliptic Plane)\n"
                  << "Usage: " << progName << " [options]\n\n"
                  << "Options:\n"
                  << "  --planet <name>   Target planet: Mercury, Venus, Earth, Mars, Jupiter, Saturn, Uranus, Neptune (default: Jupiter)\n"
                  << "  --a <value>       Initial spacecraft semi-major axis in AU (default: 3.2)\n"
                  << "  --e <value>       Initial spacecraft eccentricity [0.01..0.98] (default: 0.65)\n"
                  << "  --rp <value>      Target closest approach distance to planet in AU (default: 0.005)\n"
                  << "  --mode <type>     Maneuver type: accel (behind planet) or decel (in front of planet) (default: accel)\n"
                  << "  -h, --help        Show this help message\n\n"
                  << "Example:\n"
                  << "  " << progName << " --planet Jupiter --a 3.2 --e 0.65 --rp 0.004 --mode accel\n";
    }
};
