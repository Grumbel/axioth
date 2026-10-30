// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
//
// Phase 1 start: FPS controls (keyboard + mouse + GameController) +
// Sentinel-style height-varying grid landscape.

#include "app/window.hpp"
#include "render/camera.hpp"
#include "render/gl_loader.hpp"
#include "render/shader.hpp"
#include "world/heightmap.hpp"

#include <SDL3/SDL.h>
#include <iostream>
#include <chrono>

static const char* kVertSrc = R"(
#version 330 core
layout(location = 0) in vec3 a_pos;
layout(location = 1) in vec3 a_color;
uniform mat4 u_mvp;
out vec3 v_color;
void main() {
  v_color = a_color;
  gl_Position = u_mvp * vec4(a_pos, 1.0);
}
)";

static const char* kFragSrc = R"(
#version 330 core
in vec3 v_color;
out vec4 frag_color;
void main() {
  frag_color = vec4(v_color, 1.0);
}
)";

int main(int argc, char* argv[]) {
  (void)argc;
  (void)argv;

  try {
    axioth::Window window("Axioth – Sentinel grid", 1280, 720);

    if (!axioth::gl::load()) {
      throw std::runtime_error("Failed to load required OpenGL functions");
    }

    if (axioth::gl::GetString) {
      std::cout << "GL_VENDOR   : " << axioth::gl::GetString(GL_VENDOR)   << "\n"
                << "GL_RENDERER : " << axioth::gl::GetString(GL_RENDERER) << "\n"
                << "GL_VERSION  : " << axioth::gl::GetString(GL_VERSION)  << "\n";
    }

    axioth::gl::Enable(GL_DEPTH_TEST);
    // axioth::gl::Enable(GL_CULL_FACE); // optional later

    axioth::Shader shader;
    if (!shader.load(kVertSrc, kFragSrc)) {
      throw std::runtime_error("Failed to compile landscape shader");
    }

    // Sentinel-style stepped heightmap
    axioth::Heightmap map = axioth::Heightmap::generate_sentinel_like(48, 2026);
    axioth::HeightmapMesh mesh;
    mesh.build(map);

    axioth::Camera camera;
    // Place camera above the centre of the landscape
    const float world_size = map.size_x * map.cell_size;
    camera.pos_x = world_size * 0.5f;
    camera.pos_y = 18.0f;
    camera.pos_z = world_size * 0.5f + 28.0f;
    camera.yaw = -90.0f;
    camera.pitch = -25.0f;
    camera.update_vectors();

    std::cout << "Controls (FPS style):\n"
              << "  Keyboard: WASD / arrows – move, Space – up, Ctrl/C – down\n"
              << "  Mouse (TAB to capture) – look\n"
              << "  Gamepad: Left stick – move, Right stick – look\n"
              << "           A/Cross or RT – up, B/Circle or LT – down\n"
              << "  ESC / Start – quit\n";

    using clock = std::chrono::steady_clock;
    auto prev = clock::now();

    while (window.is_open()) {
      window.poll_events();

      auto now = clock::now();
      float dt = std::chrono::duration<float>(now - prev).count();
      prev = now;
      if (dt > 0.05f) dt = 0.05f;

      axioth::InputState in = window.sample_input(dt);
      if (in.quit) break;

      camera.apply_input(in, dt);

      axioth::gl::Viewport(0, 0, window.width(), window.height());
      axioth::gl::ClearColor(0.02f, 0.02f, 0.08f, 1.0f);
      axioth::gl::Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

      // MVP
      float view[16], proj[16], mvp[16];
      camera.view_matrix(view);
      axioth::Camera::perspective(60.0f, window.aspect(), 0.1f, 500.0f, proj);

      // mvp = proj * view (column-major multiply)
      for (int c = 0; c < 4; ++c) {
        for (int r = 0; r < 4; ++r) {
          mvp[c * 4 + r] =
              proj[0 * 4 + r] * view[c * 4 + 0] +
              proj[1 * 4 + r] * view[c * 4 + 1] +
              proj[2 * 4 + r] * view[c * 4 + 2] +
              proj[3 * 4 + r] * view[c * 4 + 3];
        }
      }

      shader.use();
      shader.set_mat4("u_mvp", mvp);
      mesh.draw();

      window.swap();
    }

    mesh.destroy();
  } catch (const std::exception& e) {
    std::cerr << "Fatal: " << e.what() << "\n";
    return 1;
  }

  return 0;
}
