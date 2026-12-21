// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ingo Ruhnke <grumbel@gmail.com>
#include "world/tunnels.hpp"

#include "procedural/primitives.hpp"
#include "world/portals.hpp"
#include "world/heightmap.hpp"
#include <glm/glm.hpp>
#include <algorithm>

namespace axioth {

using glm::vec3;

void build_tunnels(const Heightmap& map, std::vector<PrimMesh>& props) {
  for (const auto& portal : {lookout, viaduct}) {
    auto p = portal.center;
    props.push_back(PrimMesh::portal_ring(p.x,p.y,p.z, portal_radius, portal.yaw()));
  }
  auto corridor = [&](vec3 start, int count, float length, float radius, bool along_z) {
    vec3 axis = along_z ? vec3{0,0,1} : vec3{1,0,0};
    for (int i = 0; i < count; ++i) {
      auto p = start + (i+0.5f)*length*axis;
      props.push_back(PrimMesh::tunnel_segment(p.x,p.y,p.z, length, radius, along_z ? 90 : 0));
    }
  };

  corridor(viaduct.center + vec3{5,-4.5f,0}, 14, 12, 8.6f, false);
  corridor({layout::center+25, 23, layout::center-242}, 10, 12, 5, true);

  // Find straight runs where all four corners lie on the canyon floor.
  // Choose long runs first and reserve their cells to avoid intersections.
  struct Run { int x, z, count; bool along_z; };
  std::vector<Run> runs;
  for (bool along_z : {false,true}) {
    int width = along_z ? map.size_x : map.size_z;
    int length = along_z ? map.size_z : map.size_x;
    for (int line = 0; line < width; ++line) {
      int start = 0;
      for (int i = 0; i <= length; ++i) {
        int x = along_z ? line : i;
        int z = along_z ? i : line;
        if (i < length && map.corner_height(x,z) == 0 && map.corner_height(x+1,z) == 0 &&
            map.corner_height(x,z+1) == 0 && map.corner_height(x+1,z+1) == 0)
          continue;
        if (i - start >= 4)
          runs.push_back({along_z ? line : start, along_z ? start : line, i-start, along_z});
        start = i+1;
      }
    }
  }
  std::stable_sort(runs.begin(), runs.end(), [](Run a, Run b) { return a.count > b.count; });
  std::vector<bool> used(map.size_x*map.size_z);
  int remaining = 96;
  for (auto run : runs) {
    int first = run.z*map.size_x + run.x;
    int stride = run.along_z ? map.size_x : 1;
    bool free = true;
    for (int i = 0; i < run.count; ++i)
      if (used[first+i*stride]) free = false;
    if (!free) continue;

    int count = std::min(run.count, remaining);
    for (int i = 0; i < count; ++i) used[first+i*stride] = true;
    float cell = map.cell_size;
    corridor({(run.x + (run.along_z ? 0.5f : 0.0f))*cell, 0,
              (run.z + (run.along_z ? 0.0f : 0.5f))*cell},
             count, cell, cell*0.43f, run.along_z);
    remaining -= count;
    if (remaining < 4) break;
  }
}

} // namespace axioth
