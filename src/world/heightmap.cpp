// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#include "world/heightmap.hpp"
#include "render/gl_loader.hpp"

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

  void cross(float ax, float ay, float az,
             float bx, float by, float bz,
             float& ox, float& oy, float& oz) {
    ox = ay * bz - az * by;
    oy = az * bx - ax * bz;
    oz = ax * by - ay * bx;
  }

  void normalize(float& x, float& y, float& z) {
    float len = std::sqrt(x*x + y*y + z*z);
    if (len > 1e-8f) { x /= len; y /= len; z /= len; }
  }
}

Heightmap Heightmap::generate_sentinel_like(int size, unsigned seed) {
  Heightmap map;
  map.size_x = size;
  map.size_z = size;
  map.cell_size = 4.0f;     // coarse visible tiles
  map.height_scale = 2.0f;  // clear vertical steps
  map.heights.resize(static_cast<size_t>(size * size), 0);

  for (int z = 0; z < size; ++z) {
    for (int x = 0; x < size; ++x) {
      float n = 0.0f;
      float amp = 1.0f;
      float freq = 1.0f / 10.0f;
      for (int o = 0; o < 4; ++o) {
        float fx = x * freq;
        float fz = z * freq;
        int ix = static_cast<int>(std::floor(fx));
        int iz = static_cast<int>(std::floor(fz));
        float tx = fx - ix, tz = fz - iz;
        float sx = tx * tx * (3.0f - 2.0f * tx);
        float sz = tz * tz * (3.0f - 2.0f * tz);
        float a = hash01(ix, iz, seed + o * 17);
        float b = hash01(ix + 1, iz, seed + o * 17);
        float c = hash01(ix, iz + 1, seed + o * 17);
        float d = hash01(ix + 1, iz + 1, seed + o * 17);
        float ab = a + (b - a) * sx;
        float cd = c + (d - c) * sx;
        n += (ab + (cd - ab) * sz) * amp;
        amp *= 0.45f;
        freq *= 2.0f;
      }
      int h = std::clamp(static_cast<int>(std::floor(n * 8.0f)), 0, 7);
      float dx = (x - size * 0.5f) / (size * 0.5f);
      float dz = (z - size * 0.5f) / (size * 0.5f);
      if (std::sqrt(dx*dx + dz*dz) < 0.3f) h = std::max(h, 2);
      map.heights[static_cast<size_t>(z * size + x)] = h;
    }
  }
  return map;
}

void HeightmapMesh::build(const Heightmap& map, const BiomeGrid* biomes) {
  destroy();

  // Terraced tiles: flat top per cell + vertical walls between different heights.
  // Small gap / edge darkening so the grid reads clearly.
  struct Vertex {
    float x, y, z;
    float nx, ny, nz;
    float r, g, b;
  };

  std::vector<Vertex> verts;
  std::vector<unsigned> indices;

  const float cs = map.cell_size;
  const float hs = map.height_scale;
  const float max_h = 7.0f;
  // Inset top slightly so tile edges form a visible groove
  const float inset = cs * 0.04f;

  auto color_for_cell = [&](int x, int z, int h, float& r, float& g, float& b) {
    if (biomes && biomes->size_x == map.size_x && biomes->size_z == map.size_z) {
      BiomeGrid::color_for(biomes->at(x, z), h / max_h, r, g, b);
    } else {
      float shade = 0.55f + h * 0.05f;
      bool light = ((x + z) & 1) == 0;
      if (light) { r = 0.16f*shade; g = 0.58f*shade; b = 0.68f*shade; }
      else       { r = 0.07f*shade; g = 0.22f*shade; b = 0.32f*shade; }
    }
    // Stronger residual chequer so tiles read even within a biome
    bool light = ((x + z) & 1) == 0;
    float ch = light ? 1.08f : 0.90f;
    r *= ch; g *= ch; b *= ch;
  };

  auto add_quad = [&](float x0, float y0, float z0,
                      float x1, float y1, float z1,
                      float x2, float y2, float z2,
                      float x3, float y3, float z3,
                      float r, float g, float b) {
    float e1x = x1-x0, e1y = y1-y0, e1z = z1-z0;
    float e2x = x2-x0, e2y = y2-y0, e2z = z2-z0;
    float nx, ny, nz;
    cross(e1x, e1y, e1z, e2x, e2y, e2z, nx, ny, nz);
    normalize(nx, ny, nz);
    unsigned base = static_cast<unsigned>(verts.size());
    verts.push_back({x0,y0,z0, nx,ny,nz, r,g,b});
    verts.push_back({x1,y1,z1, nx,ny,nz, r,g,b});
    verts.push_back({x2,y2,z2, nx,ny,nz, r,g,b});
    verts.push_back({x3,y3,z3, nx,ny,nz, r,g,b});
    indices.push_back(base+0); indices.push_back(base+1); indices.push_back(base+2);
    indices.push_back(base+0); indices.push_back(base+2); indices.push_back(base+3);
  };

  for (int z = 0; z < map.size_z; ++z) {
    for (int x = 0; x < map.size_x; ++x) {
      int h = map.height_at(x, z);
      float y = h * hs;
      float x0 = x * cs + inset;
      float z0 = z * cs + inset;
      float x1 = (x + 1) * cs - inset;
      float z1 = (z + 1) * cs - inset;
      // Full footprint for walls (no inset) so sides meet neighbours
      float fx0 = x * cs, fz0 = z * cs;
      float fx1 = (x + 1) * cs, fz1 = (z + 1) * cs;

      float r, g, b;
      color_for_cell(x, z, h, r, g, b);

      // Flat top
      add_quad(x0, y, z0,  x1, y, z0,  x1, y, z1,  x0, y, z1,  r, g, b);

      // Edge rim (dark strip between inset top and full cell) — makes grid pop
      float er = r * 0.45f, eg = g * 0.45f, eb = b * 0.5f;
      // -Z rim
      add_quad(fx0, y, fz0,  fx1, y, fz0,  x1, y, z0,  x0, y, z0,  er, eg, eb);
      // +Z rim
      add_quad(fx1, y, fz1,  fx0, y, fz1,  x0, y, z1,  x1, y, z1,  er, eg, eb);
      // -X rim
      add_quad(fx0, y, fz1,  fx0, y, fz0,  x0, y, z0,  x0, y, z1,  er, eg, eb);
      // +X rim
      add_quad(fx1, y, fz0,  fx1, y, fz1,  x1, y, z1,  x1, y, z0,  er, eg, eb);

      // Vertical sides where we are higher than the neighbour
      float sr = r * 0.65f, sg = g * 0.65f, sb = b * 0.65f;

      auto side = [&](int nx, int nz,
                     float ax, float az, float bx, float bz) {
        int nh = map.height_at(nx, nz);
        if (h <= nh) return;
        float yb = nh * hs;
        add_quad(ax, yb, az,  bx, yb, bz,  bx, y, bz,  ax, y, az,  sr, sg, sb);
      };
      side(x, z - 1, fx1, fz0, fx0, fz0); // -Z
      side(x, z + 1, fx0, fz1, fx1, fz1); // +Z
      side(x - 1, z, fx0, fz0, fx0, fz1); // -X
      side(x + 1, z, fx1, fz1, fx1, fz0); // +X
    }
  }

  index_count = static_cast<int>(indices.size());

  gl::GenVertexArrays(1, &vao);
  gl::GenBuffers(1, &vbo);
  gl::GenBuffers(1, &ebo);
  gl::BindVertexArray(vao);
  gl::BindBuffer(GL_ARRAY_BUFFER, vbo);
  gl::BufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(verts.size() * sizeof(Vertex)),
                 verts.data(), GL_STATIC_DRAW);
  gl::BindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
  gl::BufferData(GL_ELEMENT_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(indices.size() * sizeof(unsigned)),
                 indices.data(), GL_STATIC_DRAW);
  const GLsizei stride = sizeof(Vertex);
  gl::EnableVertexAttribArray(0);
  gl::VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(0));
  gl::EnableVertexAttribArray(1);
  gl::VertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(3 * sizeof(float)));
  gl::EnableVertexAttribArray(2);
  gl::VertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(6 * sizeof(float)));
  gl::BindVertexArray(0);
}

void HeightmapMesh::destroy() {
  if (vao) { gl::DeleteVertexArrays(1, &vao); vao = 0; }
  if (vbo) { gl::DeleteBuffers(1, &vbo); vbo = 0; }
  if (ebo) { gl::DeleteBuffers(1, &ebo); ebo = 0; }
  index_count = 0;
}

void HeightmapMesh::draw() const {
  if (!vao || index_count == 0) return;
  gl::BindVertexArray(vao);
  gl::DrawElements(GL_TRIANGLES, index_count, GL_UNSIGNED_INT, nullptr);
  gl::BindVertexArray(0);
}

} // namespace axioth
