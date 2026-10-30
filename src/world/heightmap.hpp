// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

#include <vector>
#include <cstdint>

namespace axioth {

// Sentinel-style discrete heightfield.
// Each cell is a flat square at an integer height level.
// Mesh includes top quads + vertical side faces for the steps.
struct Heightmap {
  int size_x = 0;
  int size_z = 0;
  float cell_size = 2.0f;   // world size of one cell
  float height_scale = 1.5f; // vertical step size
  std::vector<int> heights; // size_x * size_z, row-major (z * size_x + x)

  int height_at(int x, int z) const {
    if (x < 0 || z < 0 || x >= size_x || z >= size_z) return 0;
    return heights[static_cast<size_t>(z * size_x + x)];
  }

  // Generate a simple classic-looking landscape (chequered hills, plateaus).
  static Heightmap generate_sentinel_like(int size, unsigned seed = 42);
};

// GPU mesh built from a Heightmap
struct HeightmapMesh {
  unsigned vao = 0;
  unsigned vbo = 0;
  unsigned ebo = 0;
  int index_count = 0;

  void build(const Heightmap& map);
  void destroy();
  void draw() const;
};

} // namespace axioth
