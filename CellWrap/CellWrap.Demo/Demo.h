#pragma once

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

// Tab switches scenes, Esc or closing the window exits.
bool Run3D(RGFW_window* window);
