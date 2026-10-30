// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

#include "world/biome_grid.hpp"
#include <vector>

namespace axioth {

// Discrete height samples. Mesh is a *terraced tile grid*: flat top per cell,
// vertical sides where heights differ — coarse, clearly visible tiles
// (Sentinel / Populous style), not a smooth continuous surface.
struct Heightmap {
  int size_x = 0;
  int size_z = 0;
  float cell_size = 4.0f;    // coarse tiles
  float height_scale = 2.0f; // taller steps so terraces read
  std::vector<int> heights;

  int height_at(int x, int z) const {
    if (x < 0 || z < 0 || x >= size_x || z >= size_z) return 0;
    return heights[static_cast<size_t>(z * size_x + x)];
  }

  float world_height_at(int x, int z) const {
    return height_at(x, z) * height_scale;
  }

  // World-space height at continuous xz (snaps to cell — discrete tiles).
  float height_at_world(float wx, float wz) const {
    int cx = static_cast<int>(wx / cell_size);
    int cz = static_cast<int>(wz / cell_size);
    return world_height_at(cx, cz);
  }

  static Heightmap generate_sentinel_like(int size, unsigned seed = 42);
};

struct HeightmapMesh {
  unsigned vao = 0;
  unsigned vbo = 0;
  unsigned ebo = 0;
  int index_count = 0;

  void build(const Heightmap& map, const BiomeGrid* biomes = nullptr);
  void destroy();
  void draw() const;
};

} // namespace axioth
