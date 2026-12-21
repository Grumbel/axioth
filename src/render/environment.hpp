// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

#include "render/shader.hpp"

namespace axioth {

struct Camera;

class Environment {
public:
  Environment();
  ~Environment();

  void begin(const float* mvp, const Camera& camera, float cell_size, float time);
  // Select the nearest copy of an object and cull it beyond the horizon.
  bool place(float x, float z, float radius);
  void draw_sky(const Camera& camera, const float* projection, float time);

  enum class Material { Object, Terrain, Chrome, Koi, Tank };
  void material(Material type);
  void tank_shadows(const float* inverse_poses, int count);
  void pose(const float* pose, float phase);

private:
  float m_x = 0, m_z = 0;
  Shader m_scene;
  Shader m_sky;
  GLuint m_empty_vao = 0;
};

} // namespace axioth
