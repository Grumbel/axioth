// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

#include "world/biome_grid.hpp"
#include "world/wrap.hpp"
#include <vector>

namespace axioth {

class Environment;

// Continuous heightmap (shared corner heights → sloping quads).
// Coarse cells + flat shading so tiles read clearly — not cubes, not smooth-shaded.
struct Heightmap {
  static constexpr int max_level = 36;
  int size_x = 0;
  int size_z = 0;
  float cell_size = 8.0f;
  float height_scale = 3.0f;
  std::vector<int> heights;

  int height_at(int x, int z) const {
    return heights[wrap(z, size_z) * size_x + wrap(x, size_x)];
  }

  float corner_height(int cx, int cz) const;
  float height_at_world(float wx, float wz) const;

  static Heightmap generate_sentinel_like(int size, unsigned seed = 42);
};

struct HeightmapMesh {
  unsigned vao = 0;
  unsigned vbo = 0;
  struct Chunk {
    float x, z, radius;
    int first, count;
  };
  std::vector<Chunk> chunks;

  void build(const Heightmap& map, const BiomeGrid* biomes = nullptr);
  void destroy();
  void draw(Environment& environment) const;
};

} // namespace axioth
