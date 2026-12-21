// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

#include "procedural/tank.hpp"
#include "world/tank_patrol.hpp"
#include <array>
#include <vector>

namespace axioth {

class Environment;
struct Camera;

class Tanks {
public:
  explicit Tanks(const Heightmap& map);
  ~Tanks();
  Tanks(const Tanks&) = delete;
  Tanks& operator=(const Tanks&) = delete;

  void park(const Heightmap& map, float x, float z, float yaw, float scale);
  void update(float dt);
  void prepare(const Heightmap& map, const Camera& camera, Environment& environment);
  void draw(Environment& environment) const;

private:
  std::array<TankModel,2> m_models;
  std::vector<TankPatrol> m_tanks;
  std::vector<glm::mat4> m_poses;
  float m_time = 0;
};

} // namespace axioth
