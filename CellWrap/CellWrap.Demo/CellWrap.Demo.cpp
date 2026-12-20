#include <cellwrap/MarchingSquares.h>
#include <cellwrap/Simulation2D.h>
#include <cellwrap/version.hpp>

#include "Demo.h"

#include <algorithm>
#include <cassert>
#include <chrono>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

constexpr int Size = 256;
constexpr int Scale = 3;
constexpr int Margin = 12;

struct Circle
{
    int x, y, radius;

    int MaxRadius() const
    {
        return std::min({x - 1, y - 1, Size - 2 - x, Size - 2 - y});
    }
};

static CellWrap::Simulation2D CreateSimulation(const std::vector<Circle>& circles)
{
    CellWrap::Simulation2D sim(Size, Size);
    for (const auto& circle : circles)
    {
        const auto [cx, cy, radius] = circle;
        assert(radius > 0 && radius <= circle.MaxRadius());
        for (int y = -radius; y <= radius; ++y)
            for (int x = -radius; x <= radius; ++x)
                if (x * x + y * y <= radius * radius)
                    sim.SetSolid(cx + x, cy + y);
    }
    return sim;
}

static void Draw(const std::vector<uint8_t>& cells, const std::vector<uint8_t>& solid, bool pixelMode)
{
    glClear(GL_COLOR_BUFFER_BIT);
    glBegin(GL_POINTS);
    for (int y = 1; y < Size - 1; ++y)
    {
        for (int x = 1; x < Size - 1; ++x)
        {
            const int i = y * Size + x;
            if (!cells[i]) continue;

            if (pixelMode && (!cells[i - 1] || !cells[i + 1] || !cells[i - Size] || !cells[i + Size]))
                glColor3ub(255, 255, 255);
            else if (solid[i])
                glColor3ub(255, 100, 100);
            else
                glColor3ub(70, 70, 70);

            glVertex2i(x, y);
        }
    }
    glEnd();
    if (pixelMode) return;

    const auto contour = CellWrap::MarchingSquares(cells, Size, Size);
    glColor3ub(255, 255, 255);
    glBegin(GL_LINES);
    for (const auto& [a, b] : contour)
    {
        glVertex2f(a.X, a.Y);
        glVertex2f(b.X, b.Y);
    }
    glEnd();
}

static bool Run2D(RGFW_window* window);

int main()
{
    std::cout << "CellWrap.Core " << CellWrap::Version() << '\n';

    constexpr int side = Size * Scale + 2 * Margin;
    std::unique_ptr<RGFW_window, decltype(&RGFW_window_close)> window(
        RGFW_createWindow("CellWrap", 0, 0, side, side, RGFW_windowOpenGL | RGFW_windowCenter | RGFW_windowNoResize),
        RGFW_window_close);
    if (!window || !RGFW_window_getContext_OpenGL(window.get()))
    {
        std::cerr << "Could not create an OpenGL context.\n";
        return 1;
    }

    RGFW_window_makeCurrentContext_OpenGL(window.get());
    const auto* version = glGetString(GL_VERSION);
    const auto* renderer = glGetString(GL_RENDERER);
    if (!version || !renderer)
    {
        std::cerr << "Could not query the OpenGL context.\n";
        return 1;
    }

    std::cout << "OpenGL " << version << " (" << renderer << ")\n";
    std::cout << "Tab switch 3D/2D   Esc quit\n"
                 "3D: LMB orbit   Wheel zoom   Space play/pause   N step   R reset   B switch Line Majority/Blur\n"
                 "2D: LMB add/drag   RMB remove   Wheel resize\n";
    glViewport(Margin, Margin, Size * Scale, Size * Scale);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glClearColor(0.05f, 0.075f, 0.11f, 1.0f);

    while (Run3D(window.get()) && Run2D(window.get())) {}
}

static bool Run2D(RGFW_window* window)
{
    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-0.5, Size - 0.5, -0.5, Size - 0.5, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glPointSize(Scale);
    glLineWidth(1.5f);
    glEnable(GL_LINE_SMOOTH);

    std::vector<Circle> circles{{128, 184, 32}, {64, 72, 32}, {192, 72, 32}};
    int blur = 14;
    int mouseX = -1, mouseY = -1;
    int dragged = -1, offsetX = 0, offsetY = 0;

    auto sim = CreateSimulation(circles);
    std::vector<std::vector<uint8_t>> frames{sim.Grid().Current};
    std::size_t step = 0;
    bool paused = false;
    bool settled = false;
    bool pixelMode = false;
    bool redraw = true;
    auto advance = [&]
    {
        if (step + 1 == frames.size() && !settled)
        {
            settled = sim.Step(blur) == 0;
            if (!settled) frames.push_back(sim.Grid().Current);
        }
        if (step + 1 < frames.size()) ++step;
        redraw = true;
    };

    using Clock = std::chrono::steady_clock;
    constexpr auto interval = std::chrono::milliseconds(16);
    auto nextStep = Clock::now() + interval;
    while (true)
    {
        bool restart = false;
        RGFW_event event;
        while (RGFW_window_checkEvent(window, &event))
        {
            if (event.type == RGFW_quit) return false;
            if (event.type == RGFW_windowRefresh) redraw = true;
            if (event.type == RGFW_keyPressed)
            {
                const auto key = event.key.value;
                if (key == RGFW_escape) return false;
                if (key == RGFW_tab && !event.key.repeat) return true;
                if (key == RGFW_f && !event.key.repeat)
                {
                    pixelMode = !pixelMode;
                    redraw = true;
                }
                if (key == RGFW_left || key == RGFW_right)
                {
                    paused = true;
                    if (key == RGFW_left && step > 0) --step;
                    if (key == RGFW_right) advance();
                    redraw = true;
                }
                if (key == RGFW_up || key == RGFW_down)
                {
                    const int value = std::clamp(blur + (key == RGFW_up ? 1 : -1), 1, Size / 2);
                    if (value != blur) { blur = value; restart = true; }
                }
            }
            if (event.type == RGFW_focusOut || event.type == RGFW_mouseLeave ||
                (event.type == RGFW_mouseButtonReleased && event.button.value == RGFW_mouseLeft))
                dragged = -1;

            if (event.type == RGFW_mousePosChanged)
            {
                mouseX = (event.mouse.x - Margin) / Scale;
                mouseY = Size - 1 - (event.mouse.y - Margin) / Scale;
                if (dragged < 0) continue;
                auto& circle = circles[dragged];
                const int edge = circle.radius + 1;
                const int x = std::clamp(mouseX + offsetX, edge, Size - 1 - edge);
                const int y = std::clamp(mouseY + offsetY, edge, Size - 1 - edge);
                if (circle.x == x && circle.y == y) continue;
                circle.x = x;
                circle.y = y;
                restart = true;
            }

            if (event.type != RGFW_mouseButtonPressed && event.type != RGFW_mouseScroll) continue;
            if (dragged >= 0) continue;
            int hit = static_cast<int>(circles.size()) - 1;
            for (; hit >= 0; --hit)
            {
                const auto [x, y, r] = circles[hit];
                const int dx = x - mouseX, dy = y - mouseY;
                if (dx * dx + dy * dy <= r * r) break;
            }

            if (event.type == RGFW_mouseScroll)
            {
                if (hit < 0 || !event.scroll.y) continue;
                auto& circle = circles[hit];
                const int r = std::clamp(circle.radius + (event.scroll.y > 0 ? 1 : -1), 1, circle.MaxRadius());
                if (r != circle.radius) { circle.radius = r; restart = true; }
            }
            else if (event.button.value == RGFW_mouseLeft)
            {
                if (hit < 0)
                {
                    Circle circle{mouseX, mouseY, 32};
                    if (circle.MaxRadius() < 1) continue;
                    circle.radius = std::min(circle.radius, circle.MaxRadius());
                    hit = static_cast<int>(circles.size());
                    circles.push_back(circle);
                    restart = true;
                }
                dragged = hit;
                offsetX = circles[hit].x - mouseX;
                offsetY = circles[hit].y - mouseY;
            }
            else if (event.button.value == RGFW_mouseRight && hit >= 0)
            {
                circles.erase(circles.begin() + hit);
                restart = true;
            }
        }

        if (restart)
        {
            sim = CreateSimulation(circles);
            frames.clear();
            frames.push_back(sim.Grid().Current);
            step = 0;
            paused = settled = false;
            redraw = true;
            nextStep = Clock::now() + interval;
        }

        const bool playing = !paused && !settled && dragged < 0;
        if (playing && Clock::now() >= nextStep)
        {
            nextStep = Clock::now() + interval;
            advance();
        }

        if (redraw)
        {
            const auto title = std::string("CellWrap 2D | Tab 3D | F ") + (pixelMode ? "Pixel" : "Marching Squares") +
                " | ←→ " + std::to_string(step) +
                (settled ? "/" + std::to_string(frames.size() - 1) : "") + "  ↑↓ Blur " + std::to_string(blur);
            RGFW_window_setName(window, title.c_str());
            Draw(frames[step], sim.Grid().Solid, pixelMode);
            RGFW_window_swapBuffers_OpenGL(window);
            redraw = false;
        }
        const auto wait = std::chrono::ceil<std::chrono::milliseconds>(nextStep - Clock::now()).count();
        RGFW_waitForEvent(playing ? std::max(0, static_cast<int>(wait)) : RGFW_eventWaitNext);
    }
}
