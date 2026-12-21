// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

#include "procedural/koi.hpp"
#include <glm/vec3.hpp>
#include <vector>

namespace axioth {

struct Camera;
struct Heightmap;
class Environment;

class SkyKoi {
public:
  explicit SkyKoi(const Heightmap& map);
  ~SkyKoi();
  SkyKoi(const SkyKoi&) = delete;
  SkyKoi& operator=(const SkyKoi&) = delete;

  void call(const Camera& camera, const Heightmap& map);
  void update(float dt);
  void draw(Environment& environment) const;

private:
  struct School {
    glm::vec3 center;
    float radius;
    float speed;
    float scale;
    float angle;
    int palette;
    bool visiting;
    float age = 0.0f;
  };

  std::array<PrimMesh, 3> m_fish;
  std::vector<School> m_schools;
  int m_next_palette = 0;
};

} // namespace axioth
