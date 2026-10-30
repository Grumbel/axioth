// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#include "app/window.hpp"

#include <stdexcept>
#include <iostream>

namespace axioth {

Window::Window(const std::string& title, int width, int height)
  : m_width(width), m_height(height)
{
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    throw std::runtime_error(std::string("SDL_Init failed: ") + SDL_GetError());
  }

  // Request OpenGL 3.3 core. We keep the feature set modest so a GLES2
  // path remains realistic later.
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
  SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

  m_window = SDL_CreateWindow(
    title.c_str(),
    width, height,
    SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE
  );
  if (!m_window) {
    SDL_Quit();
    throw std::runtime_error(std::string("SDL_CreateWindow failed: ") + SDL_GetError());
  }

  m_gl_context = SDL_GL_CreateContext(m_window);
  if (!m_gl_context) {
    SDL_DestroyWindow(m_window);
    SDL_Quit();
    throw std::runtime_error(std::string("SDL_GL_CreateContext failed: ") + SDL_GetError());
  }

  if (!SDL_GL_MakeCurrent(m_window, m_gl_context)) {
    SDL_GL_DestroyContext(m_gl_context);
    SDL_DestroyWindow(m_window);
    SDL_Quit();
    throw std::runtime_error(std::string("SDL_GL_MakeCurrent failed: ") + SDL_GetError());
  }

  SDL_GL_SetSwapInterval(1); // vsync

  m_keyboard = SDL_GetKeyboardState(nullptr);
  m_open = true;

  std::cout << "OpenGL context created (requested 3.3 core)\n";
}

Window::~Window() {
  if (m_gl_context) {
    SDL_GL_DestroyContext(m_gl_context);
    m_gl_context = nullptr;
  }
  if (m_window) {
    SDL_DestroyWindow(m_window);
    m_window = nullptr;
  }
  SDL_Quit();
}

void Window::poll_events() {
  m_mouse_dx = 0.0f;
  m_mouse_dy = 0.0f;

  SDL_Event event;
  while (SDL_PollEvent(&event)) {
    switch (event.type) {
      case SDL_EVENT_QUIT:
        m_open = false;
        break;

      case SDL_EVENT_WINDOW_RESIZED:
        m_width  = event.window.data1;
        m_height = event.window.data2;
        break;

      case SDL_EVENT_KEY_DOWN:
        if (event.key.scancode == SDL_SCANCODE_ESCAPE) {
          m_open = false;
        }
        if (event.key.scancode == SDL_SCANCODE_TAB) {
          m_mouse_captured = !m_mouse_captured;
          SDL_SetWindowRelativeMouseMode(m_window, m_mouse_captured);
        }
        break;

      case SDL_EVENT_MOUSE_MOTION:
        if (m_mouse_captured) {
          m_mouse_dx += event.motion.xrel;
          m_mouse_dy += event.motion.yrel;
        }
        break;

      default:
        break;
    }
  }
}

void Window::swap() {
  SDL_GL_SwapWindow(m_window);
}

bool Window::key_down(SDL_Scancode scancode) const {
  return m_keyboard && m_keyboard[scancode];
}

void Window::mouse_delta(float& dx, float& dy) {
  dx = m_mouse_dx;
  dy = m_mouse_dy;
  m_mouse_dx = 0.0f;
  m_mouse_dy = 0.0f;
}

} // namespace axioth
