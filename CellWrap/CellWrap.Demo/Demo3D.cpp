#include <cellwrap/Simulation3D.h>

#include "Demo.h"

#include <algorithm>
#include <chrono>
#include <string>

constexpr int Side = 64;

static bool InCube(int x, int y, int z)
{
    return x >= 38 && x <= 53 && y >= 24 && y <= 39 && z >= 24 && z <= 39;
}

static CellWrap::Simulation3D CreateScene()
{
    CellWrap::Simulation3D sim(Side, Side, Side);
    for (int z = 1; z < Side - 1; ++z)
        for (int y = 1; y < Side - 1; ++y)
            for (int x = 1; x < Side - 1; ++x)
            {
                const double dx = x - 17.5, dy = y - 31.5, dz = z - 31.5;
                const double lowerX = x - 31.5, lowerY = y - 10.5;
                if (InCube(x, y, z) || dx * dx + dy * dy + dz * dz <= 9 * 9 ||
                    lowerX * lowerX + lowerY * lowerY + dz * dz <= 8 * 8)
                    sim.SetSolid(x, y, z);
            }
    return sim;
}

static void DrawVoxels(const CellWrap::Grid3D& grid, bool shell)
{
    struct Face
    {
        int offset;
        float shade;
        int corners[4];
    };
    // Bits 0, 1, 2 of each corner select its x, y, z offsets.
    constexpr Face faces[]{
        {-1,           0.80f, {0, 4, 6, 2}},
        {1,            0.56f, {1, 3, 7, 5}},
        {-Side,        0.40f, {0, 1, 5, 4}},
        {Side,         1.00f, {2, 6, 7, 3}},
        {-Side * Side, 0.65f, {0, 2, 3, 1}},
        {Side * Side,  0.86f, {4, 5, 7, 6}},
    };
    const auto* cells = shell ? grid.Current.data() : grid.Solid.data();
    glBegin(GL_QUADS);
    for (int z = 1; z < Side - 1; ++z)
        for (int y = 1; y < Side - 1; ++y)
            for (int x = 1; x < Side - 1; ++x)
            {
                const int i = (z * Side + y) * Side + x;
                if (!cells[i] || (shell && grid.Solid[i])) continue;
                for (const auto& [offset, shade, corners] : faces)
                {
                    if (cells[i + offset]) continue;
                    if (shell) glColor4f(0.28f * shade, 0.90f * shade, shade, 0.43f);
                    else if (InCube(x, y, z)) glColor3f(shade, 0.33f * shade, 0.23f * shade);
                    else glColor3f(shade, 0.69f * shade, 0.21f * shade);
                    for (int c : corners)
                        glVertex3i(x + (c & 1), y + ((c >> 1) & 1), z + (c >> 2));
                }
            }
    glEnd();
}

static void Draw(const CellWrap::Grid3D& grid, float yaw, float pitch, float distance)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();
    glTranslatef(0, 0, -distance);
    glRotatef(pitch, 1, 0, 0);
    glRotatef(yaw, 0, 1, 0);
    glTranslatef(-Side / 2, -Side / 2, -Side / 2);

    DrawVoxels(grid, false);
    // Blend only the nearest layer of the shell, regardless of voxel order.
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    DrawVoxels(grid, true);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthFunc(GL_EQUAL);
    DrawVoxels(grid, true);
    glDepthFunc(GL_LESS);
}

bool Run3D(RGFW_window* window)
{
    glEnable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-0.35, 0.35, -0.35, 0.35, 1, 300);
    glMatrixMode(GL_MODELVIEW);

    auto sim = CreateScene();
    float yaw = -24, pitch = 18, distance = 112;
    bool dragging = false;
    bool blur = false;
    bool playing = false;
    bool settled = false;
    bool redraw = true;
    int step = 0;
    auto advance = [&]
    {
        settled = (blur ? sim.StepBlur() : sim.Step()) == 0;
        if (settled) playing = false;
        ++step;
        redraw = true;
    };

    using Clock = std::chrono::steady_clock;
    constexpr auto interval = std::chrono::milliseconds(80);
    auto nextStep = Clock::now();
    while (true)
    {
        RGFW_event event;
        while (RGFW_window_checkEvent(window, &event))
        {
            if (event.type == RGFW_quit) return false;
            if (event.type == RGFW_windowRefresh) redraw = true;
            if (event.type == RGFW_keyPressed && !event.key.repeat)
            {
                const auto key = event.key.value;
                if (key == RGFW_escape) return false;
                if (key == RGFW_tab) return true;
                if (key == RGFW_space && !settled)
                {
                    playing = !playing;
                    nextStep = Clock::now();
                    redraw = true;
                }
                if (key == RGFW_n && !settled)
                {
                    playing = false;
                    advance();
                }
                if (key == RGFW_r || key == RGFW_b)
                {
                    if (key == RGFW_b) blur = !blur;
                    sim.CreateVolume();
                    step = 0;
                    playing = settled = false;
                    redraw = true;
                }
            }
            if (event.type == RGFW_mouseButtonPressed && event.button.value == RGFW_mouseLeft)
                dragging = true;
            if (event.type == RGFW_focusOut || event.type == RGFW_mouseLeave ||
                (event.type == RGFW_mouseButtonReleased && event.button.value == RGFW_mouseLeft))
                dragging = false;
            if (event.type == RGFW_mousePosChanged && dragging)
            {
                yaw += event.mouse.vecX * 0.5f;
                pitch = std::clamp(pitch + event.mouse.vecY * 0.5f, -89.0f, 89.0f);
                redraw = true;
            }
            if (event.type == RGFW_mouseScroll && event.scroll.y)
            {
                distance = std::clamp(distance * (event.scroll.y > 0 ? 0.9f : 1.0f / 0.9f), 48.0f, 230.0f);
                redraw = true;
            }
        }

        if (playing && Clock::now() >= nextStep)
        {
            nextStep = Clock::now() + interval;
            advance();
        }
        if (redraw)
        {
            const auto title = std::string("CellWrap | B ") + (blur ? "Blur" : "Line Majority") +
                " | " + std::to_string(step) + (settled ? " Settled" : playing ? " Space Pause" : " Space Play N Step") +
                " R Reset Tab 2D";
            RGFW_window_setName(window, title.c_str());
            Draw(sim.Grid(), yaw, pitch, distance);
            RGFW_window_swapBuffers_OpenGL(window);
            redraw = false;
        }
        const auto wait = std::chrono::ceil<std::chrono::milliseconds>(nextStep - Clock::now()).count();
        RGFW_waitForEvent(playing ? std::max(0, static_cast<int>(wait)) : RGFW_eventWaitNext);
    }
}
