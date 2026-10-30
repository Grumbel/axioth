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

  // March along the ray in small steps; refine when we cross the surface.
  // Good enough for placement (not a precision physics sim).
  const float step = cs * 0.25f;
  float t = 0.0f;
  bool was_above = true;

  auto height_at_world = [&](float wx, float wz) -> float {
    // Bilinear sample of continuous heightfield
    float gx = wx / cs;
    float gz = wz / cs;
    int x0 = static_cast<int>(std::floor(gx));
    int z0 = static_cast<int>(std::floor(gz));
    float tx = gx - x0;
    float tz = gz - z0;
    float h00 = map.corner_height(x0,     z0);
    float h10 = map.corner_height(x0 + 1, z0);
    float h01 = map.corner_height(x0,     z0 + 1);
    float h11 = map.corner_height(x0 + 1, z0 + 1);
    float h0 = h00 + (h10 - h00) * tx;
    float h1 = h01 + (h11 - h01) * tx;
    return h0 + (h1 - h0) * tz;
  };

  // Start a bit forward so we don't hit under the camera immediately
  t = step;
  float prev_y = oy + dy * (t - step);
  float prev_h = height_at_world(ox + dx * (t - step), oz + dz * (t - step));
  was_above = prev_y >= prev_h;

  while (t < max_t) {
    float px = ox + dx * t;
    float py = oy + dy * t;
    float pz = oz + dz * t;

    if (px < 0.0f || pz < 0.0f || px > world_w || pz > world_d) {
      t += step;
      continue;
    }

    float h = height_at_world(px, pz);
    bool above = py >= h;

    if (was_above && !above) {
      // Crossed from above to below – binary search refine
      float t0 = t - step;
      float t1 = t;
      for (int i = 0; i < 8; ++i) {
        float tm = 0.5f * (t0 + t1);
        float mx = ox + dx * tm;
        float my = oy + dy * tm;
        float mz = oz + dz * tm;
        float mh = height_at_world(mx, mz);
        if (my >= mh) t0 = tm;
        else t1 = tm;
      }
      float th = 0.5f * (t0 + t1);
      float hx = ox + dx * th;
      float hz = oz + dz * th;
      float hy = height_at_world(hx, hz);

      result.hit = true;
      result.x = hx;
      result.y = hy;
      result.z = hz;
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
