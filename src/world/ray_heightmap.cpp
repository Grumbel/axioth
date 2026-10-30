// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#include "world/ray_heightmap.hpp"

#include <cmath>
#include <algorithm>

namespace axioth {

RayHit raycast_heightmap(const Heightmap& map,
                         float ox, float oy, float oz,
                         float dx, float dy, float dz,
                         float max_t) {
  RayHit result;
  const float cs = map.cell_size;
  const float world_w = map.size_x * cs;
  const float world_d = map.size_z * cs;
  const float step = cs * 0.2f;

  float t = step;
  bool was_above = true;

  while (t < max_t) {
    float px = ox + dx * t;
    float py = oy + dy * t;
    float pz = oz + dz * t;

    if (px < 0.0f || pz < 0.0f || px > world_w || pz > world_d) {
      t += step;
      continue;
    }

    float h = map.height_at_world(px, pz);
    bool above = py >= h;

    if (was_above && !above) {
      float t0 = t - step, t1 = t;
      for (int i = 0; i < 8; ++i) {
        float tm = 0.5f * (t0 + t1);
        float my = oy + dy * tm;
        float mh = map.height_at_world(ox + dx * tm, oz + dz * tm);
        if (my >= mh) t0 = tm; else t1 = tm;
      }
      float th = 0.5f * (t0 + t1);
      float hx = ox + dx * th;
      float hz = oz + dz * th;
      float hy = map.height_at_world(hx, hz);
      result.hit = true;
      result.x = hx; result.y = hy; result.z = hz;
      result.t = th;
      result.cell_x = std::clamp(static_cast<int>(hx / cs), 0, map.size_x - 1);
      result.cell_z = std::clamp(static_cast<int>(hz / cs), 0, map.size_z - 1);
      return result;
    }
    was_above = above;
    t += step;
  }
  return result;
}

} // namespace axioth
