// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

#include <glm/glm.hpp>

namespace axioth {

struct Heightmap;

// A zero radius parks the tank at the center facing the specified angle.
struct TankPatrol {
  glm::vec2 center;
  float radius, angle, speed, scale;
  float travel = 0;

  glm::mat4 pose(const Heightmap& map) const;
  bool passable(const Heightmap& map) const;
  void advance(float dt);
};

} // namespace axioth
