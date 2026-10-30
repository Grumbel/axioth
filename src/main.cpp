// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
//
// Phase 0 skeleton: SDL3 window + OpenGL 3.3 core context + free-fly
// camera. Clears to a dark blue void. No geometry yet.

#include "app/window.hpp"
#include "render/camera.hpp"
#include "render/gl_loader.hpp"

#include <SDL3/SDL.h>
#include <iostream>
#include <chrono>

int main(int argc, char* argv[]) {
  (void)argc;
  (void)argv;

  try {
    axioth::Window window("Axioth – Phase 0 skeleton", 1280, 720);

    if (!axioth::gl::load()) {
      throw std::runtime_error("Failed to load required OpenGL functions");
    }

    if (axioth::gl::GetString) {
      std::cout << "GL_VENDOR   : " << axioth::gl::GetString(GL_VENDOR)   << "\n"
                << "GL_RENDERER : " << axioth::gl::GetString(GL_RENDERER) << "\n"
                << "GL_VERSION  : " << axioth::gl::GetString(GL_VERSION)  << "\n";
    }

    axioth::gl::Enable(GL_DEPTH_TEST);

    axioth::Camera camera;
    camera.update_vectors();

    std::cout << "Controls:\n"
              << "  WASD / Space / Ctrl  – move\n"
              << "  Mouse (TAB to capture) – look\n"
              << "  ESC – quit\n";

    using clock = std::chrono::steady_clock;
    auto prev = clock::now();

    while (window.is_open()) {
      window.poll_events();

      auto now = clock::now();
      float dt = std::chrono::duration<float>(now - prev).count();
      prev = now;
      if (dt > 0.05f) dt = 0.05f;

      if (window.mouse_captured()) {
        float mdx = 0.0f, mdy = 0.0f;
        window.mouse_delta(mdx, mdy);
        camera.apply_mouse(mdx, mdy);
      }

      const bool forward = window.key_down(SDL_SCANCODE_W);
      const bool back    = window.key_down(SDL_SCANCODE_S);
      const bool left    = window.key_down(SDL_SCANCODE_A);
      const bool right   = window.key_down(SDL_SCANCODE_D);
      const bool up      = window.key_down(SDL_SCANCODE_SPACE);
      const bool down    = window.key_down(SDL_SCANCODE_LCTRL) ||
                           window.key_down(SDL_SCANCODE_RCTRL);
      camera.apply_keyboard(dt, forward, back, left, right, up, down);

      axioth::gl::Viewport(0, 0, window.width(), window.height());

      // Classic dark CGI void
      axioth::gl::ClearColor(0.02f, 0.02f, 0.08f, 1.0f);
      axioth::gl::Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

      window.swap();
    }
  } catch (const std::exception& e) {
    std::cerr << "Fatal: " << e.what() << "\n";
    return 1;
  }

  return 0;
}
