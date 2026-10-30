// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#include "app/window.hpp"

#include <stdexcept>
#include <iostream>
#include <cmath>
#include <algorithm>

namespace axioth {

namespace {
  float apply_deadzone(float v, float dead) {
    if (std::fabs(v) < dead) return 0.0f;
    // Rescale so the usable range is 0..1 outside the deadzone
    float sign = v > 0.0f ? 1.0f : -1.0f;
    return sign * (std::fabs(v) - dead) / (1.0f - dead);
  }
}

Window::Window(const std::string& title, int width, int height)
  : m_width(width), m_height(height)
{
  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
    throw std::runtime_error(std::string("SDL_Init failed: ") + SDL_GetError());
  }

  // Request OpenGL 3.3 core. Keep feature set modest for a future GLES2 path.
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
  open_controllers();
  m_open = true;

  std::cout << "OpenGL context created (requested 3.3 core)\n";
  if (!m_gamepads.empty()) {
    std::cout << "GameController(s) connected: " << m_gamepads.size() << "\n";
  }
}

Window::~Window() {
  close_controllers();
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

void Window::open_controllers() {
  close_controllers();
  int count = 0;
  SDL_JoystickID* ids = SDL_GetGamepads(&count);
  if (!ids) return;
  for (int i = 0; i < count; ++i) {
    SDL_Gamepad* pad = SDL_OpenGamepad(ids[i]);
    if (pad) {
      m_gamepads.push_back(pad);
      const char* name = SDL_GetGamepadName(pad);
      std::cout << "  Opened gamepad: " << (name ? name : "(unknown)") << "\n";
    }
  }
  SDL_free(ids);
}

void Window::close_controllers() {
  for (SDL_Gamepad* pad : m_gamepads) {
    if (pad) SDL_CloseGamepad(pad);
  }
  m_gamepads.clear();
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

      case SDL_EVENT_GAMEPAD_ADDED:
      case SDL_EVENT_GAMEPAD_REMOVED:
        open_controllers();
        break;

      default:
        break;
    }
  }
}

InputState Window::sample_input(float /*dt*/) {
  InputState in;
  in.mouse_captured = m_mouse_captured;
  in.quit = !m_open;

  // --- Keyboard (digital) ---
  if (key_down(SDL_SCANCODE_W) || key_down(SDL_SCANCODE_UP))    in.move_z += 1.0f;
  if (key_down(SDL_SCANCODE_S) || key_down(SDL_SCANCODE_DOWN))  in.move_z -= 1.0f;
  if (key_down(SDL_SCANCODE_D) || key_down(SDL_SCANCODE_RIGHT)) in.move_x += 1.0f;
  if (key_down(SDL_SCANCODE_A) || key_down(SDL_SCANCODE_LEFT))  in.move_x -= 1.0f;
  if (key_down(SDL_SCANCODE_SPACE))                             in.move_y += 1.0f;
  if (key_down(SDL_SCANCODE_LCTRL) || key_down(SDL_SCANCODE_RCTRL) ||
      key_down(SDL_SCANCODE_C))                                 in.move_y -= 1.0f;

  // --- Mouse look (when captured) ---
  if (m_mouse_captured) {
    in.look_x += m_mouse_dx;
    in.look_y += m_mouse_dy;
  }

  // --- GameController (standard FPS layout) ---
  // Left stick: move XZ
  // Right stick: look
  // A / Cross or left stick click / triggers can be used later for actions
  // Right shoulder / left shoulder or D-pad for vertical if desired
  for (SDL_Gamepad* pad : m_gamepads) {
    if (!pad) continue;

    // Left stick → move
    float lx = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX) / 32767.0f;
    float ly = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY) / 32767.0f;
    lx = apply_deadzone(lx, kStickDeadzone);
    ly = apply_deadzone(ly, kStickDeadzone);
    in.move_x += lx;
    in.move_z -= ly; // forward is negative Y on stick usually inverted for FPS

    // Right stick → look
    float rx = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTX) / 32767.0f;
    float ry = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTY) / 32767.0f;
    rx = apply_deadzone(rx, kStickDeadzone);
    ry = apply_deadzone(ry, kStickDeadzone);
    // Scale stick look so it feels similar to mouse (tweakable)
    const float stick_look_scale = 4.0f;
    in.look_x += rx * stick_look_scale * 60.0f; // roughly degrees-ish per frame at 60 Hz
    in.look_y += ry * stick_look_scale * 60.0f;

    // Vertical: A / Cross = up, B / Circle = down (or triggers)
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_SOUTH)) // A / Cross
      in.move_y += 1.0f;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_EAST))  // B / Circle
      in.move_y -= 1.0f;

    // Also allow triggers for vertical
    float lt = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) / 32767.0f;
    float rt = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) / 32767.0f;
    if (lt > 0.2f) in.move_y -= lt;
    if (rt > 0.2f) in.move_y += rt;

    // Start button also quits for convenience on pure controller
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_START))
      in.quit = true;
  }

  // Clamp movement to unit length so diagonal is not faster
  float mlen = std::sqrt(in.move_x * in.move_x + in.move_y * in.move_y + in.move_z * in.move_z);
  if (mlen > 1.0f) {
    in.move_x /= mlen;
    in.move_y /= mlen;
    in.move_z /= mlen;
  }

  return in;
}

void Window::swap() {
  SDL_GL_SwapWindow(m_window);
}

bool Window::key_down(SDL_Scancode scancode) const {
  return m_keyboard && m_keyboard[scancode];
}

} // namespace axioth
