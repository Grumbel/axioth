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

  void begin(const float* mvp, const Camera& camera, float cell_size);
  void draw_sky(const Camera& camera, const float* projection, float time);

  enum class Material { Object, Terrain, Chrome, Koi };
  void material(Material type);
  void koi_pose(const float* pose, float phase);

private:
  Shader m_scene;
  Shader m_sky;
  GLuint m_empty_vao = 0;
};

} // namespace axioth
