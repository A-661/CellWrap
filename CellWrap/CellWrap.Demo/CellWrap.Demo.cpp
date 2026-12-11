#include <cellwrap/version.hpp>

#define RGFWDEF
#define RGFW_OPENGL
#include "third_party/RGFW.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

#include <iostream>
#include <memory>

int main()
{
    std::cout << "CellWrap.Core " << CellWrap::Version() << '\n';

    std::unique_ptr<RGFW_window, decltype(&RGFW_window_close)> window(
        RGFW_createWindow("CellWrap", 0, 0, 1, 1, RGFW_windowOpenGL | RGFW_windowHide),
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
    return 0;
}
