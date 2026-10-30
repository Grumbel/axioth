// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

// Minimal OpenGL function loader for the subset we need right now.
// Keeps us independent of glad/glew while the project is small.

#include <SDL3/SDL.h>

using GLenum  = unsigned int;
using GLbitfield = unsigned int;
using GLfloat = float;
using GLint   = int;
using GLsizei = int;
using GLuint  = unsigned int;
using GLboolean = unsigned char;

#define GL_COLOR_BUFFER_BIT 0x00004000
#define GL_DEPTH_BUFFER_BIT 0x00000100
#define GL_DEPTH_TEST       0x0B71
#define GL_TRUE             1
#define GL_FALSE            0
#define GL_VERSION          0x1F02
#define GL_RENDERER         0x1F01
#define GL_VENDOR           0x1F00

namespace axioth::gl {

using PFNGLCLEARCOLORPROC = void (*)(GLfloat, GLfloat, GLfloat, GLfloat);
using PFNGLCLEARPROC      = void (*)(GLbitfield);
using PFNGLVIEWPORTPROC   = void (*)(GLint, GLint, GLsizei, GLsizei);
using PFNGLENABLEPROC     = void (*)(GLenum);
using PFNGLGETSTRINGPROC  = const unsigned char* (*)(GLenum);

inline PFNGLCLEARCOLORPROC ClearColor = nullptr;
inline PFNGLCLEARPROC      Clear      = nullptr;
inline PFNGLVIEWPORTPROC   Viewport   = nullptr;
inline PFNGLENABLEPROC     Enable     = nullptr;
inline PFNGLGETSTRINGPROC  GetString  = nullptr;

inline bool load() {
  ClearColor = reinterpret_cast<PFNGLCLEARCOLORPROC>(SDL_GL_GetProcAddress("glClearColor"));
  Clear      = reinterpret_cast<PFNGLCLEARPROC>(SDL_GL_GetProcAddress("glClear"));
  Viewport   = reinterpret_cast<PFNGLVIEWPORTPROC>(SDL_GL_GetProcAddress("glViewport"));
  Enable     = reinterpret_cast<PFNGLENABLEPROC>(SDL_GL_GetProcAddress("glEnable"));
  GetString  = reinterpret_cast<PFNGLGETSTRINGPROC>(SDL_GL_GetProcAddress("glGetString"));

  return ClearColor && Clear && Viewport && Enable && GetString;
}

} // namespace axioth::gl
