// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ingo Ruhnke <grumbel@gmail.com>
#include "world/layout.hpp"
#include "world/ray_heightmap.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace {
void check(bool valid, const char* message) {
  if (!valid) throw std::runtime_error(message);
}
}

int main() {
  using namespace axioth;
  auto map = Heightmap::generate_sentinel_like(layout::cells, 2026);
  float peak = 0;
  for (int z = 0; z <= map.size_z; ++z) {
    for (int x = 0; x <= map.size_x; ++x) {
      float h = map.corner_height(x,z);
      peak = std::max(peak,h);
      check(h == map.corner_height(x-map.size_x,z+map.size_z), "Mismatched corner");
      float u = (x+0.25f)*map.cell_size, v = (z+0.75f)*map.cell_size;
      float y = map.height_at_world(u,v);
      check(y == map.height_at_world(u-layout::extent,v+layout::extent), "Mismatched slope");
      check(y == 0.25f*h + 0.25f*map.corner_height(x+1,z+1) + 0.5f*map.corner_height(x,z+1),
            "Surface disagrees with terrain triangle");
    }
  }
  check(peak > 80, "Missing highlands");
  check(shortest_delta(layout::extent-1,layout::extent) == -1, "Wrong nearest image");

  Heightmap flat{4,4,8,1,std::vector<int>(16)};
  auto hit = raycast_heightmap(flat, 30,5,2, 1,-1,-1);
  check(hit.hit && hit.x == 3 && hit.z == 29 && hit.t == 5 &&
        hit.cell_x == 0 && hit.cell_z == 3, "Missed a hit across two seams");
  check(!raycast_heightmap(flat, 30,5,2, 1,-1,-1, 4).hit, "Ray exceeded its range");
  check(!raycast_heightmap(flat, 8,5,8, 1,0,1).hit, "Horizontal ray hit flat ground");
  flat.heights[0] = 8;
  auto vertical = raycast_heightmap(flat, -2,5,-2, 0,-1,0);
  check(vertical.hit && vertical.y == 1.5f && vertical.t == 3.5f, "Wrong diagonal height");
}
