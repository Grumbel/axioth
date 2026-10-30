// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

#include "world/biome_grid.hpp"
#include <vector>

namespace axioth {

// Discrete height samples on a regular grid (cell centres conceptually).
// Mesh is a *continuous* heightfield: shared corner vertices, sloping quads.
// Not per-cell pyramid blocks.
struct Heightmap {
  int size_x = 0;
  int size_z = 0;
  float cell_size = 2.0f;
  float height_scale = 1.5f;
  std::vector<int> heights; // size_x * size_z

  int height_at(int x, int z) const {
    if (x < 0 || z < 0 || x >= size_x || z >= size_z) return 0;
    return heights[static_cast<size_t>(z * size_x + x)];
  }

  // Corner height at grid point (cx, cz) where cx in [0, size_x], cz in [0, size_z].
  // Average of the up to 4 cells that touch this corner → continuous surface.
  float corner_height(int cx, int cz) const {
    float sum = 0.0f;
    int n = 0;
    // cells: (cx-1,cz-1), (cx,cz-1), (cx-1,cz), (cx,cz)
    auto acc = [&](int x, int z) {
      if (x >= 0 && z >= 0 && x < size_x && z < size_z) {
        sum += static_cast<float>(height_at(x, z));
        ++n;
      }
    };
    acc(cx - 1, cz - 1);
    acc(cx,     cz - 1);
    acc(cx - 1, cz);
    acc(cx,     cz);
    if (n == 0) return 0.0f;
    return (sum / static_cast<float>(n)) * height_scale;
  }

  float world_height_at(int x, int z) const {
    return height_at(x, z) * height_scale;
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
