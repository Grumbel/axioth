// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#include "world/heightmap.hpp"
#include "world/layout.hpp"
#include <glm/common.hpp>
#include <glm/gtc/constants.hpp>

#include <cmath>
#include <algorithm>
#include <vector>

namespace axioth {

namespace {
  unsigned hash_u(unsigned x, unsigned z, unsigned seed) {
    unsigned h = seed;
    h ^= x * 374761393u;
    h ^= z * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
  }
  float hash01(unsigned x, unsigned z, unsigned seed) {
    return (hash_u(x, z, seed) & 0xFFFFFFu) / static_cast<float>(0xFFFFFFu);
  }
}

float Heightmap::corner_height(int cx, int cz) const {
  return (height_at(cx-1,cz-1) + height_at(cx,cz-1) +
          height_at(cx-1,cz) + height_at(cx,cz)) * (0.25f * height_scale);
}

float Heightmap::height_at_world(float wx, float wz) const {
  float gx = wx / cell_size;
  float gz = wz / cell_size;
  int x = static_cast<int>(std::floor(gx));
  int z = static_cast<int>(std::floor(gz));
  float u = gx-x, v = gz-z;
  // Match the diagonal shared by the two rendered triangles.
  float a = corner_height(x,z), b = corner_height(x+1,z+1);
  if (u > v) return (1-u)*a + v*b + (u-v)*corner_height(x+1,z);
  return (1-v)*a + u*b + (v-u)*corner_height(x,z+1);
}

Heightmap Heightmap::generate_sentinel_like(int size, unsigned seed) {
  Heightmap map;
  map.size_x = map.size_z = size;
  map.cell_size = layout::cell_size;
  map.heights.resize(size * size);

  // Integer lattice periods and wrapped samples close every octave, even
  // where the highest ridges continue over an edge of the map.
  auto noise = [&](float x, float z, int period, unsigned salt) {
    float fx = x*period/size, fz = z*period/size;
    int i = std::floor(fx), j = std::floor(fz);
    float u = glm::smoothstep(0.0f, 1.0f, fx-i);
    float v = glm::smoothstep(0.0f, 1.0f, fz-j);
    auto sample = [&](int a, int b) {
      return hash01(wrap(a,period), wrap(b,period), seed+salt);
    };
    return std::lerp(std::lerp(sample(i,j), sample(i+1,j), u),
                     std::lerp(sample(i,j+1), sample(i+1,j+1), u), v);
  };
  for (int z = 0; z < size; ++z) {
    for (int x = 0; x < size; ++x) {
      float u = x+0.5f, v = z+0.5f;
      float dx = u-size*0.5f, dz = v-size*0.5f;
      float detail = noise(u,v,24,17) + 0.48f*noise(u,v,48,34)
                   + 0.22f*noise(u,v,96,51);
      float ridge = 1.0f-std::abs(2.0f*noise(u,v,11,68)-1.0f);
      float highlands = glm::smoothstep(0.20f, 0.80f, noise(u,v,6,0));
      float hills = 2.0f + 6.0f*detail + highlands*(5.0f+23.0f*ridge*ridge);
      // A low shelf around the lookout keeps the central sky open.
      float outer = glm::smoothstep(16.0f, 40.0f, std::hypot(dx,dz));
      float shelf = 5.0f + 2.5f*detail;
      // Taper the ridges around the valley leading out of the basin.
      float valley = std::abs(dx-0.36f*dz);
      float bank = glm::smoothstep(3.0f, 23.0f, valley);
      float basin = glm::smoothstep(-70.0f, -44.0f, dz) * glm::smoothstep(0.0f, 15.0f, -dz);
      float height = std::lerp(shelf, hills, outer*(1.0f-basin*(1.0f-bank)));

      // Leave space for the elevated passages and their approaches.
      auto pass = [&](float x0, float x1, float z0, float z1) {
        float d = std::max({x0-dx, dx-x1, z0-dz, dz-z1});
        height = std::min(height, 7.0f + 2.5f*std::max(0.0f,d));
      };
      pass(-32, -5, -12, -8);
      pass(1, 5, -33, -14);
      map.heights[z*size+x] = std::clamp(static_cast<int>(height), 0, max_level);
    }
  }

  // Winding valleys lower both banks progressively. The main canyons
  // loop back into themselves across the edges of the world.
  auto cut = [&](int x, int z, float distance, float width, int floor) {
    int& h = map.heights[wrap(z,size)*size + wrap(x,size)];
    int bank = floor + static_cast<int>(std::max(0.0f,distance-width)*5.0f);
    h = std::min(h, bank);
  };
  for (int z = 0; z < size; ++z) {
    for (int x = 0; x < size; ++x) {
      float u = glm::two_pi<float>() * (x-size/2)/size;
      float v = glm::two_pi<float>() * (z-size/2)/size;
      float a = z-size/2 + 1.5f - 3.0f*std::sin(3*u) - 1.5f*std::sin(7*u);
      float b = x-size/2 + 10.0f + 4.0f*std::sin(3*v) - 2.0f*std::sin(5*v);
      cut(x,z,std::abs(a), 2.0f, 0);
      cut(x,z,std::abs(b), 2.0f, 0);
      float c = x-z + 0.32f*size + 5.0f*std::sin(4*v);
      cut(x,z,std::abs(shortest_delta(c, static_cast<float>(size))), 3.0f, 1);
    }
  }

  for (int i = 0; i < size/5; ++i) {
    int cx = hash_u(i, 0, seed) % size;
    int cz = hash_u(i, 1, seed) % size;
    if (std::hypot(cx-size/2,cz-size/2) < 19) continue;
    int radius = 3 + i%5;
    for (int z = -radius-7; z <= radius+7; ++z)
      for (int x = -radius-7; x <= radius+7; ++x)
        cut(cx+x,cz+z,std::hypot(x,z),radius,0);
  }
  return map;
}

} // namespace axioth
