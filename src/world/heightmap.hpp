// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

#include "world/biome_grid.hpp"
#include <vector>

namespace axioth {

// Continuous heightmap (shared corner heights → sloping quads).
// Coarse cells + flat shading so tiles read clearly — not cubes, not smooth-shaded.
struct Heightmap {
  int size_x = 0;
  int size_z = 0;
  float cell_size = 4.0f;
  float height_scale = 2.0f;
  std::vector<int> heights;

  int height_at(int x, int z) const {
    if (x < 0 || z < 0 || x >= size_x || z >= size_z) return 0;
    return heights[static_cast<size_t>(z * size_x + x)];
  }

  float corner_height(int cx, int cz) const;
  float world_height_at(int x, int z) const {
    return height_at(x, z) * height_scale;
  }
  float height_at_world(float wx, float wz) const;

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
