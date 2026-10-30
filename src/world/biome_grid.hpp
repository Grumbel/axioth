// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

#include <vector>
#include <cstdint>

namespace axioth {

// Per-cell procedural colour fields derived from L-system-style processes.
// Combined with height to form biomes on the landscape.
struct BiomeCell {
  int   region   = 0;     // branch / maze region id
  float path_t   = 0.0f;  // 0..1 along visit order
  int   depth    = 0;     // branch depth at first visit
  bool  excluded = false; // Sierpiński-style mask
};

struct BiomeGrid {
  int size_x = 0;
  int size_z = 0;
  std::vector<BiomeCell> cells;

  BiomeCell& at(int x, int z) {
    return cells[static_cast<size_t>(z * size_x + x)];
  }
  const BiomeCell& at(int x, int z) const {
    return cells[static_cast<size_t>(z * size_x + x)];
  }

  void resize(int sx, int sz);

  // Orthogonal branching maze L-system on the grid (90° turtle).
  // Fills region, path_t, depth for visited cells.
  void fill_branching_maze(unsigned seed, int max_steps = 0);

  // Sierpiński carpet-style exclusion mask (recursive center holes).
  void fill_sierpinski_mask(int levels = 3);

  // Map cell fields + height → RGB in classic muted CGI palette.
  // height_norm is 0..1.
  static void color_for(const BiomeCell& c, float height_norm,
                        float& r, float& g, float& b);
};

} // namespace axioth
