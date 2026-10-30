// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

#include <SDL3/SDL.h>
#include <string>
#include <vector>

namespace axioth {

// Aggregated input for FPS-style control (keyboard + mouse + gamepad).
struct InputState {
  // Movement (normalized roughly -1..1, keyboard is digital)
  float move_x = 0.0f; // strafe right
  float move_y = 0.0f; // up (space / right stick Y or trigger later)
  float move_z = 0.0f; // forward

  // Look (degrees-ish delta this frame, or stick value)
  float look_x = 0.0f; // yaw
  float look_y = 0.0f; // pitch

  bool quit = false;
  bool mouse_captured = false;
};

class Window {
public:
  Window(const std::string& title, int width, int height);
  ~Window();

  Window(const Window&) = delete;
  Window& operator=(const Window&) = delete;

  bool is_open() const { return m_open; }
  void poll_events();
  void swap();

  // Call once per frame after poll_events to get combined keyboard+mouse+gamepad state.
  InputState sample_input(float dt);

  SDL_Window* sdl_window() const { return m_window; }
  SDL_GLContext gl_context() const { return m_gl_context; }

  int width() const { return m_width; }
  int height() const { return m_height; }
  float aspect() const {
    return m_height > 0 ? static_cast<float>(m_width) / static_cast<float>(m_height) : 1.0f;
  }

  bool key_down(SDL_Scancode scancode) const;
  bool mouse_captured() const { return m_mouse_captured; }

private:
  void open_controllers();
  void close_controllers();

  SDL_Window*   m_window     = nullptr;
  SDL_GLContext m_gl_context = nullptr;
  bool          m_open       = false;
  int           m_width      = 0;
  int           m_height     = 0;

  bool  m_mouse_captured = false;
  float m_mouse_dx = 0.0f;
  float m_mouse_dy = 0.0f;

  const bool* m_keyboard = nullptr;

  std::vector<SDL_Gamepad*> m_gamepads;

  // Deadzone for analog sticks
  static constexpr float kStickDeadzone = 0.15f;
};

} // namespace axioth
