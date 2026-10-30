// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

#include <SDL3/SDL.h>
#include <string>

namespace axioth {

class Window {
public:
  Window(const std::string& title, int width, int height);
  ~Window();

  Window(const Window&) = delete;
  Window& operator=(const Window&) = delete;

  bool is_open() const { return m_open; }
  void poll_events();
  void swap();

  SDL_Window* sdl_window() const { return m_window; }
  SDL_GLContext gl_context() const { return m_gl_context; }

  int width() const { return m_width; }
  int height() const { return m_height; }
  float aspect() const {
    return m_height > 0 ? static_cast<float>(m_width) / static_cast<float>(m_height) : 1.0f;
  }

  bool key_down(SDL_Scancode scancode) const;
  void mouse_delta(float& dx, float& dy);
  bool mouse_captured() const { return m_mouse_captured; }

private:
  SDL_Window*   m_window     = nullptr;
  SDL_GLContext m_gl_context = nullptr;
  bool          m_open       = false;
  int           m_width      = 0;
  int           m_height     = 0;

  bool  m_mouse_captured = false;
  float m_mouse_dx = 0.0f;
  float m_mouse_dy = 0.0f;

  const bool* m_keyboard = nullptr;
};

} // namespace axioth
