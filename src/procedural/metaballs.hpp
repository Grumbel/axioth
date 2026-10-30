// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

// Metaball field – stub for upcoming isosurface mesh / raymarch.
// See docs/metaballs.md.

#include <vector>

namespace axioth {

struct Metaball {
  float x, y, z;
  float radius;
};

struct MetaballField {
  std::vector<Metaball> balls;
  float threshold = 1.0f;

  float sample(float px, float py, float pz) const {
    float sum = 0.0f;
    for (const auto& b : balls) {
      float dx = px - b.x, dy = py - b.y, dz = pz - b.z;
      float d2 = dx*dx + dy*dy + dz*dz;
      if (d2 < 1e-8f) d2 = 1e-8f;
      sum += (b.radius * b.radius) / d2;
    }
    return sum;
  }

  // Future: void build_mesh(... marching cubes ...);
};

} // namespace axioth
