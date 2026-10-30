// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#include "world/biome_grid.hpp"

#include <cmath>
#include <algorithm>
#include <stack>
#include <queue>
#include <random>

namespace axioth {

void BiomeGrid::resize(int sx, int sz) {
  size_x = sx;
  size_z = sz;
  cells.assign(static_cast<size_t>(sx * sz), BiomeCell{});
}

void BiomeGrid::fill_branching_maze(unsigned seed, int max_steps) {
  if (size_x <= 0 || size_z <= 0) return;

  // Classic orthogonal exploration with a stack (DFS maze) + occasional
  // random branches. Each new branch starts a new region id. Visit order
  // gives path_t; stack depth gives depth.
  //
  // This is the "Orthogonal Branching Maze" profile: cellular partitioning
  // into organic region clusters.

  std::mt19937 rng(seed);
  std::uniform_int_distribution<int> coin(0, 1);

  const int total = size_x * size_z;
  if (max_steps <= 0) max_steps = total * 2;

  std::vector<uint8_t> visited(static_cast<size_t>(total), 0);

  struct Node {
    int x, z;
    int depth;
    int region;
  };

  // Four orthogonal headings
  static const int dx[4] = { 1, 0, -1, 0 };
  static const int dz[4] = { 0, 1,  0, -1 };

  std::stack<Node> stk;
  int start_x = size_x / 2;
  int start_z = size_z / 2;
  stk.push({start_x, start_z, 0, 0});

  int visit_order = 0;
  int next_region = 1;
  int steps = 0;

  auto idx = [&](int x, int z) {
    return z * size_x + x;
  };

  while (!stk.empty() && steps < max_steps) {
    Node cur = stk.top();
    stk.pop();
    ++steps;

    if (cur.x < 0 || cur.z < 0 || cur.x >= size_x || cur.z >= size_z)
      continue;
    int id = idx(cur.x, cur.z);
    if (visited[static_cast<size_t>(id)])
      continue;

    visited[static_cast<size_t>(id)] = 1;
    BiomeCell& cell = cells[static_cast<size_t>(id)];
    cell.region = cur.region;
    cell.depth  = cur.depth;
    cell.path_t = static_cast<float>(visit_order) / static_cast<float>(std::max(total - 1, 1));
    ++visit_order;

    // Shuffle neighbour order
    int order[4] = {0, 1, 2, 3};
    for (int i = 3; i > 0; --i) {
      std::uniform_int_distribution<int> dist(0, i);
      int j = dist(rng);
      std::swap(order[i], order[j]);
    }

    int pushed = 0;
    for (int k = 0; k < 4; ++k) {
      int dir = order[k];
      int nx = cur.x + dx[dir];
      int nz = cur.z + dz[dir];
      if (nx < 0 || nz < 0 || nx >= size_x || nz >= size_z) continue;
      if (visited[static_cast<size_t>(idx(nx, nz))]) continue;

      // Occasionally start a new region (branch identity)
      int reg = cur.region;
      if (pushed > 0 && coin(rng) == 0) {
        reg = next_region++;
        if (next_region > 12) next_region = 1; // keep palette small
      }

      stk.push({nx, nz, cur.depth + 1, reg});
      ++pushed;
    }
  }

  // Any unvisited cells: assign a quiet "edge void" region
  for (int z = 0; z < size_z; ++z) {
    for (int x = 0; x < size_x; ++x) {
      int id = idx(x, z);
      if (!visited[static_cast<size_t>(id)]) {
        BiomeCell& cell = cells[static_cast<size_t>(id)];
        cell.region = 0;
        cell.depth  = 0;
        cell.path_t = 1.0f;
      }
    }
  }
}

void BiomeGrid::fill_sierpinski_mask(int levels) {
  // Recursive center exclusion on a power-of-three style partition.
  // For non-power-of-three grids we still test the local 3-way digit
  // condition (classic Sierpiński carpet coordinate test generalised).
  if (size_x <= 0 || size_z <= 0) return;

  auto is_excluded = [&](int x, int z) -> bool {
    int lx = x;
    int lz = z;
    for (int i = 0; i < levels; ++i) {
      if (lx % 3 == 1 && lz % 3 == 1)
        return true;
      lx /= 3;
      lz /= 3;
      if (lx == 0 && lz == 0) break;
    }
    return false;
  };

  for (int z = 0; z < size_z; ++z) {
    for (int x = 0; x < size_x; ++x) {
      at(x, z).excluded = is_excluded(x, z);
    }
  }
}

void BiomeGrid::color_for(const BiomeCell& c, float height_norm,
                          float& r, float& g, float& b) {
  // Classic muted CGI biomes – neon-adjacent but not loud.
  // region selects palette; path_t and height shift within it.
  struct RGB { float r, g, b; };
  static const RGB palettes[] = {
    {0.10f, 0.45f, 0.55f}, // 0 teal
    {0.45f, 0.20f, 0.55f}, // 1 violet
    {0.55f, 0.40f, 0.15f}, // 2 amber
    {0.20f, 0.50f, 0.30f}, // 3 phosphor green
    {0.15f, 0.25f, 0.55f}, // 4 deep blue
    {0.50f, 0.25f, 0.30f}, // 5 rose
    {0.30f, 0.45f, 0.40f}, // 6 sage
    {0.40f, 0.35f, 0.20f}, // 7 olive
  };
  constexpr int n_pal = 8;
  int pi = c.region % n_pal;
  if (pi < 0) pi = 0;
  RGB base = palettes[pi];

  // path_t: subtle hue-ish shift along the maze path
  float pt = c.path_t;
  base.r = base.r * (0.85f + 0.3f * pt) + 0.05f * (1.0f - pt);
  base.g = base.g * (0.9f  + 0.2f * (1.0f - pt));
  base.b = base.b * (0.85f + 0.25f * pt);

  // height: peaks a bit lighter / cooler
  float h = std::clamp(height_norm, 0.0f, 1.0f);
  float lift = 0.55f + 0.45f * h;
  r = base.r * lift;
  g = base.g * lift;
  b = base.b * lift;

  // residual micro-chequer for structure (very low weight)
  // applied by caller via x,z if desired – here we only use biome fields

  if (c.excluded) {
    // Sierpiński holes → near-void
    r *= 0.15f;
    g *= 0.15f;
    b *= 0.25f;
  }

  // mild depth darkening in deep branches
  float dshade = 1.0f - std::min(c.depth, 12) * 0.03f;
  r *= dshade;
  g *= dshade;
  b *= dshade;
}

} // namespace axioth
