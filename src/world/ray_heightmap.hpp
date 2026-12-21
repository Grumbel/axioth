// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

#include "world/heightmap.hpp"

namespace axioth {

struct RayHit {
  bool hit = false;
  float x = 0, y = 0, z = 0;
  int cell_x = 0, cell_z = 0;
  float t = 0;
};

// First downward crossing of the tiled mesh. Hit positions wrap into the base tile.
RayHit raycast_heightmap(const Heightmap& map,
                         float ox, float oy, float oz,
                         float dx, float dy, float dz,
                         float max_t = 500.0f);

} // namespace axioth
