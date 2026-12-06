/*
Визуализация через библиотеку raylib и сохранение картинок
Перевод координат в пиксели, отрисовка кадров и создание анимации, управление камерой и тп
*/

#include "Renderer.hpp"     // классы renderer, simulation, vec2 и библиотека raylib
#include <algorithm>
#include <cmath>
#include <filesystem>

Renderer::Renderer(int w, int h) : width_(w), height_(h), simWidth_(static_cast<int>(w * 0.62)) {}
// конструктор
// запускается один раз при создании объекта - окна для анимации

Vector2 Renderer::toScreen(const Vec2& p) const         // перевод координат в пиксели
{
    return 
    {
        static_cast<float>(simWidth_ * 0.5 + (p.x - camCenter_.x) * pxPerAU_),
        static_cast<float>(height_ * 0.5 - (p.y - camCenter_.y) * pxPerAU_)     // переход камеры к другой точке, координаты на экране меняются
    };      // минус тк (0, 0) - верхний левый угол, ось смотрит вниз
}
// vector2 - структура из raylib типо вектора в пикселях
// raylib принимает float а не double

void Renderer::updateCamera(const Simulation& sim)  // вызов в мейне перед отрисовкой каждого кадра
{
    double orbitR = std::max(0.3, sim.getPlanet().pos.length());    // минимальное расстояние от солнца до планеты
    if (!initScale_)    // только первый раз при запуске программы срабатывает
    {
        pxPerAU_ = (std::min(simWidth_, height_) * 0.38) / orbitR;      // масштаб 
        initScale_ = true;
    }

    if (IsKeyPressed(KEY_F))        // клавиша F
    {
        followPlanet_ = !followPlanet_;     // переключение 
        if (followPlanet_)      // если отслеживание - увеличение масштаба
        {
            pxPerAU_ *= 12.0;
        } 
        else 
        {
            camCenter_ = {0.0, 0.0};
            pxPerAU_ = (std::min(simWidth_, height_) * 0.38) / orbitR;      // иначе ничего, как обычно, возврат обратно
        }
    }

    if (followPlanet_)      // включено -> центр камеры - планета
    {
        camCenter_ = sim.getPlanet().pos;
    } 
    else if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT))         // зажата ли правая кнопка мыши
    {
        Vector2 d = GetMouseDelta();        // сдвиг камеры по отслеживанию сдвига мыши
        camCenter_.x -= d.x / pxPerAU_;
        camCenter_.y += d.y / pxPerAU_;
    }

    float wheel = GetMouseWheelMove();      // колёсико мышки
    if (wheel != 0.0f && GetMouseX() < simWidth_)   // курсор у космоса а не графиков справа
    {
        pxPerAU_ = std::clamp(pxPerAU_ * (wheel > 0 ? 1.15 : 1.0 / 1.15), 5.0, 50000.0);        // масштаб но в пределах
    }
}

void Renderer::draw(const Simulation& sim, const SimulationConfig& cfg, bool paused, int speedMult)     // рисовалка
{
    BeginDrawing();     // подготовка холста для рисования нового кадра 
    ClearBackground({10, 12, 20, 255});     //стирает прошлый кадр, закрашивает выбранным цветов  (r g b прозрачность)
    drawSpace(sim, paused, speedMult);      // левая часть экрана - космос
    drawPanel(sim, cfg, speedMult);         // правая часть - панель и графики
    EndDrawing();                           // вывод картинки на монитор
}

void Renderer::drawSpace(const Simulation& sim, bool paused, int speedMult)     // рисовалка космоса - оси, орбиту, хвосты, тела и баннеры
{
    BeginScissorMode(0, 0, simWidth_, height_);         // задаёт прямоугольник космоса, всё чтот вне режет
    Vector2 orig = toScreen({0.0, 0.0});            // экранные координаты центра СС

    DrawLine(0, static_cast<int>(orig.y), simWidth_, static_cast<int>(orig.y), {25, 30, 45, 255});
    DrawLine(static_cast<int>(orig.x), 0, static_cast<int>(orig.x), height_, {25, 30, 45, 255});        // координатные оси
    DrawCircleLines(static_cast<int>(orig.x), static_cast<int>(orig.y),         // орбита, центр и радиус
                    static_cast<float>(sim.getPlanet().pos.length() * pxPerAU_), {35, 45, 65, 255});

    auto drawBodyTrail = [&](const Body& b, Color c)    // рисовалка следа тела b цвета c
    {
        for (size_t i = 1; i < b.trail.size(); ++i) 
        {
            DrawLineV(toScreen(b.trail.at(i - 1)), toScreen(b.trail.at(i)), c);     // прорисовка линий следа
        }
    };
    drawBodyTrail(sim.getPlanet(), {80, 140, 220, 120});            // прорисовка следа объектов
    drawBodyTrail(sim.getSatellite(), {255, 180, 60, 220});

    float sunR = std::max(8.0f, static_cast<float>(sim.getSun().radius * pxPerAU_));        // объект минимум 8 пикселей
    DrawCircleV(orig, sunR, GOLD);      // кружок солнца

    Vector2 pScr = toScreen(sim.getPlanet().pos);       // позиция планеты на экране
    float plR = std::max(6.0f, static_cast<float>(sim.getPlanet().radius * pxPerAU_));      // радиус планеты
    DrawCircleV(pScr, plR, SKYBLUE);        // кружок планеты
    DrawText(sim.getPlanet().name.c_str(), static_cast<int>(pScr.x + plR + 5), static_cast<int>(pScr.y - 8), 16, SKYBLUE);
    // текст  (16 - размер в пикселях)      c_str() - си строка
    Vector2 sScr = toScreen(sim.getSatellite().pos);      // положение спутника
    DrawCircleV(sScr, 4.0f, WHITE);     // кружок спутника
    DrawText("Probe", static_cast<int>(sScr.x + 7), static_cast<int>(sScr.y - 7), 14, RAYWHITE);
    // текст спутника

    DrawText("[SPACE] Pause | [R] Restart | [1/2/3] Speed | [F] Follow | [S] Save", 15, 15, 14, LIGHTGRAY); // текст кнопок
    DrawText(TextFormat("Time: %.3f yr | Speed: %dx | Cam: %s", sim.getTime(), speedMult, followPlanet_ ? "Planet" : "Sun"),
             15, 38, 16, RAYWHITE);     // текст статистики     textformat подставляет числа в шаблон

    if (sim.isCrashed()) 
    {
        DrawRectangle(simWidth_ / 2 - 200, height_ / 2 - 30, 400, 60, {180, 20, 20, 230});  // красный прямоугольник с надписью столкновение
        DrawText("COLLISION DETECTED! Halted.", simWidth_ / 2 - 145, height_ / 2 - 10, 18, WHITE);
    } 
    else if (sim.isFinished()) 
    {
        DrawRectangle(simWidth_ / 2 - 180, 70, 360, 36, {20, 120, 60, 210});
        DrawText("Complete! Press [R] to replay.", simWidth_ / 2 - 140, 80, 16, WHITE);
    } 
    else if (paused) 
    {
        DrawText("PAUSED", 15, 65, 20, YELLOW);
    }
    EndScissorMode();       // выключение ножниц для рисовалки другой панели
}

void Renderer::drawPanel(const Simulation& sim, const SimulationConfig& cfg, int speedMult)     // рисовалка панели
{
    int px = simWidth_, pw = width_ - simWidth_, pad = 20, y = 14;  // левый край и ширина панели вместе с отступом 
    DrawRectangle(px, 0, pw, height_, {18, 22, 34, 255});       // заливка панели для понимания где что
    DrawLine(px, 0, px, height_, {50, 60, 85, 255});            // рамка

    DrawText("MISSION PARAMETERS  ([S] Save Plots)", px + pad, y, 16, SKYBLUE);     // текст
    y += 22;

    const auto& tel = sim.getTelemetry();       // ссылка на массив точек телеметрии, не копирует
    constexpr double K = 4.74047;               // коэффициентп перевода скорости
    double v0 = tel.empty() ? 0.0 : tel.front().speed * K;      // нач скорость спутника
    double v = tel.empty() ? 0.0 : tel.back().speed * K;        // скорость сейчас

    DrawText(TextFormat("Target: %s (%s) | a=%.2f AU, e=%.2f\nTarget rp: %.4f AU (Min: %.4f AU)\n"      // параметры, кинематика
                        "V0: %.2f -> V: %.2f km/s (dV: %+.2f) | Rate: %dx",
                        sim.getPlanet().name.c_str(),       // название планеты
                        cfg.maneuver == ManeuverType::Accelerate ? "Accel" : "Decel",       // тормоз / разгон
                        cfg.satSemiMajorAxis, cfg.satEccentricity,          // параметры орбиты
                        cfg.targetPeriapsis, sim.getMinDistanceReached(),   // заданное сближение и уже достигнутое 
                        v0, v, v - v0, speedMult),      //скорости и скорость симуляции
             px + pad, y, 14, RAYWHITE); // координаты текста

    y += 78;
    int plotH = (height_ - y - 68) / 3;     // высота графика
    float boxW = static_cast<float>(pw - 2 * pad);      // ширина рамки графика

    drawPlot({static_cast<float>(px + pad), static_cast<float>(y), boxW, static_cast<float>(plotH)},    // графики
             tel.data(), tel.size(), false, "1. Velocity Angle (deg) vs Time (yr)", GREEN);             // угла от времени
    y += plotH + 22;

    drawPlot({static_cast<float>(px + pad), static_cast<float>(y), boxW, static_cast<float>(plotH)},
             tel.data(), tel.size(), true, "2. Heliocentric Speed (km/s) vs Time (yr)", ORANGE);        // скорости от времени
    y += plotH + 22;

    double rOrbit = sim.getPlanet().pos.length();
    double rHill = rOrbit * std::cbrt(sim.getPlanet().mass / 3.0);      // сфера Хилла
    drawHodograph({static_cast<float>(px + pad), static_cast<float>(y), boxW, static_cast<float>(plotH)},       // годограф
                  tel.data(), tel.size(), std::max(0.15, rHill));       // есть минимум чтобы участок не сжался в точку
}

void Renderer::drawPlot(Rectangle box, const TelemetryPoint* data, size_t count, bool isSpeed, const char* title, Color col) 
{
    DrawText(title, static_cast<int>(box.x), static_cast<int>(box.y) - 18, 14, RAYWHITE);       // пишет название
    DrawRectangleRec(box, {12, 15, 24, 255});               // заливка фона внутри рамки
    DrawRectangleLinesEx(box, 1.0f, {55, 65, 90, 255});     // обводка рамки 
    if (count < 2) return;                                  // если точек меньше двух не делает ничего

    float padL = 54.0f, padR = 16.0f, padT = 14.0f, padB = 26.0f;
    Rectangle area = {box.x + padL, box.y + padT, box.width - padL - padR, box.height - padT - padB};
    if (area.width <= 10.0f || area.height <= 10.0f) return;        
    // рабочая область внутри рамки, страховка что не будет меньше минимума

    constexpr double K = 4.74047;
    double minV = 1e9, maxV = -1e9;
    for (size_t i = 0; i < count; ++i) 
    {
        double val = isSpeed ? data[i].speed * K : data[i].angleDeg;    // поиск минимума / максимума 
        minV = std::min(minV, val);
        maxV = std::max(maxV, val);
    }
    double margin = std::max(1.0, (maxV - minV) * 0.1);
    minV -= margin;
    maxV += margin;

    double minT = data->time;       // границы по времени, min - первая точка массива
    double maxT = std::max(data[count - 1].time, minT + 0.01);      // 0.01 чтоб не было нигде деления на 0

    int yTicks = 4;     // 5 горизонтальных линий 
    for (int i = 0; i <= yTicks; ++i) {
        float frac = static_cast<float>(i) / yTicks;
        float py = area.y + area.height - frac * area.height;   // экранная координата Y линии сетки
        double val = minV + frac * (maxV - minV);               // её значение в единицах измерения
        DrawLine(static_cast<int>(area.x), static_cast<int>(py),
                 static_cast<int>(area.x + area.width), static_cast<int>(py), {30, 38, 55, 255});       // линия
        DrawLine(static_cast<int>(area.x - 4), static_cast<int>(py),        // зубцы
                 static_cast<int>(area.x), static_cast<int>(py), LIGHTGRAY);            // линия
        DrawText(TextFormat("%.1f", val), static_cast<int>(box.x + 6), static_cast<int>(py - 6), 11, LIGHTGRAY);
    }

    // аналогично для вертикалей
    int xTicks = 5;
    for (int i = 0; i <= xTicks; ++i) 
    {
        float frac = static_cast<float>(i) / xTicks;
        float px = area.x + frac * area.width;
        double tVal = minT + frac * (maxT - minT);
        DrawLine(static_cast<int>(px), static_cast<int>(area.y),
                 static_cast<int>(px), static_cast<int>(area.y + area.height), {30, 38, 55, 255});
        DrawLine(static_cast<int>(px), static_cast<int>(area.y + area.height),
                 static_cast<int>(px), static_cast<int>(area.y + area.height + 4), LIGHTGRAY);
        DrawText(TextFormat("%.2f", tVal), static_cast<int>(px - 12), static_cast<int>(area.y + area.height + 6), 11, LIGHTGRAY);
    }

    DrawLine(static_cast<int>(area.x), static_cast<int>(area.y),
             static_cast<int>(area.x), static_cast<int>(area.y + area.height), LIGHTGRAY);
    DrawLine(static_cast<int>(area.x), static_cast<int>(area.y + area.height),
             static_cast<int>(area.x + area.width), static_cast<int>(area.y + area.height), LIGHTGRAY);
    DrawText("t [yr]", static_cast<int>(area.x + area.width - 32), static_cast<int>(area.y + area.height - 15), 11, GRAY);

    size_t step = std::max(size_t(1), count / 600);     // пикселей мало, поэтому рисовать 30к точек не стоит, делаем шаг
    Vector2 prev{}, last{};
    for (size_t i = 0; i < count; i += step) 
    {
        double val = isSpeed ? data[i].speed * K : data[i].angleDeg;
        Vector2 cur = 
        {
            area.x + static_cast<float>((data[i].time - minT) / (maxT - minT)) * area.width,
            area.y + area.height - static_cast<float>((val - minV) / (maxV - minV)) * area.height
        };
        if (i > 0) DrawLineEx(prev, cur, 2.2f, col);    // рисует жирную линию толщиной 2.2 пикселя
        prev = cur;
        last = cur;
    }
    DrawCircleV(last, 3.5f, WHITE);     // яркая точка в конце траектории - аппарат
}

// аналогично годограф отрисовываем
void Renderer::drawHodograph(Rectangle box, const TelemetryPoint* data, size_t count, double sphereOfInfluence) 
{
    DrawText("3. Hodograph: v_phi vs v_r (km/s) | Yellow = Flyby", static_cast<int>(box.x), static_cast<int>(box.y) - 18, 14, RAYWHITE);
    DrawRectangleRec(box, {12, 15, 24, 255});
    DrawRectangleLinesEx(box, 1.0f, {55, 65, 90, 255});
    if (count < 2) return;

    float padL = 54.0f, padR = 16.0f, padT = 14.0f, padB = 26.0f;
    Rectangle area = {box.x + padL, box.y + padT, box.width - padL - padR, box.height - padT - padB};
    if (area.width <= 10.0f || area.height <= 10.0f) return;

    constexpr double K = 4.74047;
    double minX = 1e9, maxX = -1e9, minY = 1e9, maxY = -1e9;
    for (size_t i = 0; i < count; ++i) 
    {
        minX = std::min(minX, data[i].vr * K);
        maxX = std::max(maxX, data[i].vr * K);
        minY = std::min(minY, data[i].vphi * K);
        maxY = std::max(maxY, data[i].vphi * K);
    }
    double padX = std::max(1.5, (maxX - minX) * 0.12), padY = std::max(1.5, (maxY - minY) * 0.12);
    minX -= padX; maxX += padX; minY -= padY; maxY += padY;

    auto toArea = [&](double vr, double vphi) -> Vector2 
    {
        return 
        {
            area.x + static_cast<float>((vr * K - minX) / (maxX - minX)) * area.width,
            area.y + area.height - static_cast<float>((vphi * K - minY) / (maxY - minY)) * area.height
        };
    };      // пока что точки поставили

    int yTicks = 4;
    for (int i = 0; i <= yTicks; ++i)           // теперь линии
    {
        float frac = static_cast<float>(i) / yTicks;
        float py = area.y + area.height - frac * area.height;
        double val = minY + frac * (maxY - minY);
        DrawLine(static_cast<int>(area.x), static_cast<int>(py),
                 static_cast<int>(area.x + area.width), static_cast<int>(py), {30, 38, 55, 255});
        DrawText(TextFormat("%.1f", val), static_cast<int>(box.x + 6), static_cast<int>(py - 6), 11, LIGHTGRAY);
    }

    int xTicks = 5;
    for (int i = 0; i <= xTicks; ++i) 
    {
        float frac = static_cast<float>(i) / xTicks;
        float px = area.x + frac * area.width;
        double val = minX + frac * (maxX - minX);
        DrawLine(static_cast<int>(px), static_cast<int>(area.y),
                 static_cast<int>(px), static_cast<int>(area.y + area.height), {30, 38, 55, 255});
        DrawText(TextFormat("%.1f", val), static_cast<int>(px - 10), static_cast<int>(area.y + area.height + 6), 11, LIGHTGRAY);
    }

    if (minX < 0.0 && maxX > 0.0)       // нулевые линии
    {
        float zeroX = toArea(0.0, 0.0).x;
        DrawLine(static_cast<int>(zeroX), static_cast<int>(area.y),
                 static_cast<int>(zeroX), static_cast<int>(area.y + area.height), {75, 90, 120, 255});
    }
    if (minY < 0.0 && maxY > 0.0) 
    {
        float zeroY = toArea(0.0, 0.0).y;
        DrawLine(static_cast<int>(area.x), static_cast<int>(zeroY),
                 static_cast<int>(area.x + area.width), static_cast<int>(zeroY), {75, 90, 120, 255});
    }

    DrawLine(static_cast<int>(area.x), static_cast<int>(area.y),
             static_cast<int>(area.x), static_cast<int>(area.y + area.height), LIGHTGRAY);
    DrawLine(static_cast<int>(area.x), static_cast<int>(area.y + area.height),
             static_cast<int>(area.x + area.width), static_cast<int>(area.y + area.height), LIGHTGRAY);     // рамка осей
    DrawText("v_phi", static_cast<int>(area.x + 6), static_cast<int>(area.y + 4), 11, GRAY);        // подписи осей
    DrawText("v_r [km/s]", static_cast<int>(area.x + area.width - 58), static_cast<int>(area.y + area.height - 15), 11, GRAY);

    size_t step = std::max(size_t(1), count / 600);     // отрисовка кривой годографа как ранее графиков
    Vector2 prev = toArea(data->vr, data->vphi);
    Vector2 startPt = prev;
    Vector2 lastPt = prev;

    for (size_t i = step; i < count; i += step) 
    {
        Vector2 cur = toArea(data[i].vr, data[i].vphi);
        bool inFlybyZone = (data[i].distToPlanet <= sphereOfInfluence);     // цвет кривой (вблизи меняется)
        DrawLineEx(prev, cur, inFlybyZone ? 3.5f : 2.2f, inFlybyZone ? YELLOW : SKYBLUE);
        prev = cur;
        lastPt = cur;
    }

    DrawCircleV(startPt, 4.0f, GREEN);      // точки начала и конца выделены
    DrawText("Start", static_cast<int>(startPt.x) + 6, static_cast<int>(startPt.y) - 6, 11, GREEN);
    DrawCircleV(lastPt, 4.0f, WHITE);
}

void Renderer::saveAllPlots(const Simulation& sim, const std::string& folderPath) 
{
    std::filesystem::create_directories(folderPath);        // создание папки

    double rOrbit = sim.getPlanet().pos.length();   
    double rHill = std::max(0.15, rOrbit * std::cbrt(sim.getPlanet().mass / 3.0));  // сфера Хилла
    std::string prefix = folderPath + "/" + sim.getPlanet().name;   // название файла

    auto exportSingle = [&](const TelemetryPoint* ptr, size_t count, int type,
                            const std::string& title, const std::string& suffix) 
                            {
        if (count < 2) return;
        const int imgW = 960;
        const int imgH = 480;
        RenderTexture2D target = LoadRenderTexture(imgW, imgH);     // создание высококачественного холста

        BeginTextureMode(target);       // переключает рисование на новый холст
        ClearBackground({15, 18, 28, 255});     // заливка
        Rectangle box = {30, 42, imgW - 60, imgH - 60};     // область рисования
        if (type == 0) 
        {
            drawPlot(box, ptr, count, false, title.c_str(), GREEN);
        } 
        else if (type == 1) 
        {
            drawPlot(box, ptr, count, true, title.c_str(), ORANGE);
        } 
        else 
        {
            drawHodograph(box, ptr, count, rHill);
        }
        EndTextureMode();       // конец рисовашки

        Image img = LoadImageFromTexture(target.texture);   // перекачивание нарисованной картинки с видеокарты в оперативку
        ImageFlipVertical(&img);        // перевернуть для скачивания
        ExportImage(img, (prefix + suffix).c_str());    // сохранение картинок на диск
        UnloadImage(img);       // освобождение памяти 
        UnloadRenderTexture(target);
    };

    auto exportSet = [&](const TelemetryPoint* ptr, size_t count, const std::string& tag, const std::string& desc) 
    {
        if (count < 2) return;
        exportSingle(ptr, count, 0, "Velocity Angle (deg) - " + desc, "_" + tag + "_1_angle.png");
        exportSingle(ptr, count, 1, "Heliocentric Speed (km/s) - " + desc, "_" + tag + "_2_speed.png");
        exportSingle(ptr, count, 2, "Hodograph - " + desc, "_" + tag + "_3_hodograph.png");
    };

    const auto& allData = sim.getTelemetry();
    exportSet(allData.data(), allData.size(), "full", "Full Mission");  // сохранение графиков за всю миссию

    auto zoomData = allData;
    zoomData.clear();       // контейнер для точек
    double tCenter = sim.getClosestApproachTime();      // момент сближения
    for (const auto& pt : allData) 
    {
        if (std::abs(pt.time - tCenter) <= 0.25)    // смотрит точки внутри промежутка0.5 лет
        {
            zoomData.push_back(pt);
        }
    }
    exportSet(zoomData.data(), zoomData.size(), "zoom", "Periapsis Flyby");     // для сближения
}