// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#include "world/ray_heightmap.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace axioth {

RayHit raycast_heightmap(const Heightmap& map,
                         float ox, float oy, float oz,
                         float dx, float dy, float dz,
                         float max_t) {
  // The mesh edges lie on three families of lines (x, z and x-z).
  // Between successive crossings the signed height is linear, so even
  // a narrow ridge or a hit just across a world seam needs no probing.
  struct Crossing { float next, step; };
  auto crossings = [&](float origin, float direction) -> Crossing {
    if (direction == 0) return {std::numeric_limits<float>::infinity(), 0};
    float cell = origin/map.cell_size;
    float boundary = direction > 0 ? std::floor(cell)+1 : std::ceil(cell)-1;
    return {(boundary*map.cell_size-origin)/direction, map.cell_size/std::abs(direction)};
  };
  Crossing edges[] = {crossings(ox,dx), crossings(oz,dz), crossings(ox-oz,dx-dz)};
  float start = 0;
  float above = oy - map.height_at_world(ox,oz);
  while (start < max_t) {
    float end = std::min({max_t, edges[0].next, edges[1].next, edges[2].next});
    float height = oy + dy*end - map.height_at_world(ox+dx*end,oz+dz*end);
    if (above >= 0 && height <= 0 && height < above) {
      float t = std::lerp(start, end, above/(above-height));
      float x = wrap(ox+dx*t, map.size_x*map.cell_size);
      float z = wrap(oz+dz*t, map.size_z*map.cell_size);
      return {true, x, map.height_at_world(x,z), z,
              static_cast<int>(x/map.cell_size), static_cast<int>(z/map.cell_size), t};
    }
    for (auto& edge : edges)
      if (edge.next <= end) edge.next += edge.step;
    start = end;
    above = height;
  }
  return {};
}

} // namespace axioth
