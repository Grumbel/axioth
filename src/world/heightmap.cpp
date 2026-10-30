// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#include "world/heightmap.hpp"
#include "render/gl_loader.hpp"

#include <cmath>
#include <algorithm>
#include <vector>
#include <tuple>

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
  map.cell_size = 2.0f;
  map.height_scale = 1.5f;
  map.heights.resize(static_cast<size_t>(size * size), 0);

  for (int z = 0; z < size; ++z) {
    for (int x = 0; x < size; ++x) {
      float n = 0.0f;
      float amp = 1.0f;
      float freq = 1.0f / 12.0f;
      for (int o = 0; o < 4; ++o) {
        float fx = x * freq;
        float fz = z * freq;
        int ix = static_cast<int>(std::floor(fx));
        int iz = static_cast<int>(std::floor(fz));
        float tx = fx - ix;
        float tz = fz - iz;
        float sx = tx * tx * (3.0f - 2.0f * tx);
        float sz = tz * tz * (3.0f - 2.0f * tz);

        float a = hash01(ix,     iz,     seed + o * 17);
        float b = hash01(ix + 1, iz,     seed + o * 17);
        float c = hash01(ix,     iz + 1, seed + o * 17);
        float d = hash01(ix + 1, iz + 1, seed + o * 17);
        float ab = a + (b - a) * sx;
        float cd = c + (d - c) * sx;
        n += (ab + (cd - ab) * sz) * amp;

        amp *= 0.45f;
        freq *= 2.1f;
      }

      int h = static_cast<int>(std::floor(n * 9.0f));
      h = std::clamp(h, 0, 8);

      float dx = (x - size * 0.5f) / (size * 0.5f);
      float dz = (z - size * 0.5f) / (size * 0.5f);
      float dist = std::sqrt(dx * dx + dz * dz);
      if (dist < 0.35f) h = std::max(h, 3);

      map.heights[static_cast<size_t>(z * size + x)] = h;
    }
  }

  return map;
}

void HeightmapMesh::build(const Heightmap& map, const BiomeGrid* biomes) {
  destroy();

  struct Vertex {
    float x, y, z;
    float nx, ny, nz;
    float r, g, b;
  };

  std::vector<Vertex> verts;
  std::vector<unsigned> indices;

  const float cs = map.cell_size;
  const float hs = map.height_scale;
  const float inset = cs * 0.28f;
  const float max_h = 8.0f; // matches generator clamp

  auto color_for_cell = [&](int x, int z, int h, float& r, float& g, float& b) {
    if (biomes && biomes->size_x == map.size_x && biomes->size_z == map.size_z) {
      BiomeGrid::color_for(biomes->at(x, z), h / max_h, r, g, b);
      // tiny residual chequer for structure
      const bool light = ((x + z) & 1) == 0;
      float ch = light ? 1.04f : 0.96f;
      r *= ch; g *= ch; b *= ch;
    } else {
      const bool light = ((x + z) & 1) == 0;
      float shade = 0.55f + h * 0.045f;
      if (light) { r = 0.16f * shade; g = 0.58f * shade; b = 0.68f * shade; }
      else       { r = 0.07f * shade; g = 0.22f * shade; b = 0.32f * shade; }
    }
  };

  auto add_quad = [&](float x0, float y0, float z0,
                      float x1, float y1, float z1,
                      float x2, float y2, float z2,
                      float x3, float y3, float z3,
                      float r, float g, float b) {
    float e1x = x1 - x0, e1y = y1 - y0, e1z = z1 - z0;
    float e2x = x2 - x0, e2y = y2 - y0, e2z = z2 - z0;
    float nx, ny, nz;
    cross(e1x, e1y, e1z, e2x, e2y, e2z, nx, ny, nz);
    normalize(nx, ny, nz);

    unsigned base = static_cast<unsigned>(verts.size());
    verts.push_back({x0, y0, z0, nx, ny, nz, r, g, b});
    verts.push_back({x1, y1, z1, nx, ny, nz, r, g, b});
    verts.push_back({x2, y2, z2, nx, ny, nz, r, g, b});
    verts.push_back({x3, y3, z3, nx, ny, nz, r, g, b});
    indices.push_back(base + 0);
    indices.push_back(base + 1);
    indices.push_back(base + 2);
    indices.push_back(base + 0);
    indices.push_back(base + 2);
    indices.push_back(base + 3);
  };

  for (int z = 0; z < map.size_z; ++z) {
    for (int x = 0; x < map.size_x; ++x) {
      int h = map.height_at(x, z);
      float y_top = h * hs;

      int h_min = h;
      h_min = std::min(h_min, map.height_at(x - 1, z));
      h_min = std::min(h_min, map.height_at(x + 1, z));
      h_min = std::min(h_min, map.height_at(x, z - 1));
      h_min = std::min(h_min, map.height_at(x, z + 1));
      h_min = std::min(h_min, map.height_at(x - 1, z - 1));
      h_min = std::min(h_min, map.height_at(x + 1, z - 1));
      h_min = std::min(h_min, map.height_at(x - 1, z + 1));
      h_min = std::min(h_min, map.height_at(x + 1, z + 1));
      float y_base = h_min * hs;

      float x0 = x * cs, z0 = z * cs;
      float x1 = x0 + cs, z1 = z0 + cs;
      float ix0 = x0 + inset, iz0 = z0 + inset;
      float ix1 = x1 - inset, iz1 = z1 - inset;

      float r, g, b;
      color_for_cell(x, z, h, r, g, b);

      add_quad(ix0, y_top, iz0, ix1, y_top, iz0, ix1, y_top, iz1, ix0, y_top, iz1, r, g, b);

      float sr = r * 0.75f, sg = g * 0.75f, sb = b * 0.75f;
      add_quad(ix0, y_top, iz0, ix1, y_top, iz0, x1, y_base, z0, x0, y_base, z0, sr, sg, sb);
      add_quad(ix1, y_top, iz1, ix0, y_top, iz1, x0, y_base, z1, x1, y_base, z1, sr*0.95f, sg*0.95f, sb*0.95f);
      add_quad(ix0, y_top, iz1, ix0, y_top, iz0, x0, y_base, z0, x0, y_base, z1, sr*0.85f, sg*0.85f, sb*0.85f);
      add_quad(ix1, y_top, iz0, ix1, y_top, iz1, x1, y_base, z1, x1, y_base, z0, sr*0.9f, sg*0.9f, sb*0.9f);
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
