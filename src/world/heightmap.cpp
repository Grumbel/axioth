// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#include "world/heightmap.hpp"
#include "render/gl_loader.hpp"

#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <vector>

namespace axioth {

namespace {
  // Simple deterministic hash for procedural heights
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

Heightmap Heightmap::generate_sentinel_like(int size, unsigned seed) {
  Heightmap map;
  map.size_x = size;
  map.size_z = size;
  map.cell_size = 2.0f;
  map.height_scale = 1.5f;
  map.heights.resize(static_cast<size_t>(size * size), 0);

  // Multi-octave value noise → discrete height levels (classic Sentinel feel)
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
        // Smoothstep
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

      // Map to discrete levels 0..8 (Sentinel-like stepped landscape)
      int h = static_cast<int>(std::floor(n * 9.0f));
      h = std::clamp(h, 0, 8);

      // Gentle central plateau bias so the middle is interesting
      float dx = (x - size * 0.5f) / (size * 0.5f);
      float dz = (z - size * 0.5f) / (size * 0.5f);
      float dist = std::sqrt(dx * dx + dz * dz);
      if (dist < 0.35f) h = std::max(h, 3);

      map.heights[static_cast<size_t>(z * size + x)] = h;
    }
  }

  return map;
}

void HeightmapMesh::build(const Heightmap& map) {
  destroy();

  struct Vertex {
    float x, y, z;
    float r, g, b;
  };

  std::vector<Vertex> verts;
  std::vector<unsigned> indices;

  const float cs = map.cell_size;
  const float hs = map.height_scale;

  // Two classic colours for the chequer (dark / light cyan-ish, Sentinel mood)
  auto color_for = [](int x, int z, int h) -> std::tuple<float,float,float> {
    const bool light = ((x + z) & 1) == 0;
    // Slight height tint
    float shade = 0.55f + h * 0.04f;
    if (light) {
      return {0.15f * shade, 0.55f * shade, 0.65f * shade};
    } else {
      return {0.08f * shade, 0.25f * shade, 0.35f * shade};
    }
  };

  auto add_quad = [&](float x0, float y0, float z0,
                      float x1, float y1, float z1,
                      float x2, float y2, float z2,
                      float x3, float y3, float z3,
                      float r, float g, float b) {
    unsigned base = static_cast<unsigned>(verts.size());
    verts.push_back({x0, y0, z0, r, g, b});
    verts.push_back({x1, y1, z1, r, g, b});
    verts.push_back({x2, y2, z2, r, g, b});
    verts.push_back({x3, y3, z3, r, g, b});
    // two triangles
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
      float y = h * hs;
      float x0 = x * cs;
      float z0 = z * cs;
      float x1 = x0 + cs;
      float z1 = z0 + cs;

      auto [r, g, b] = color_for(x, z, h);

      // Top face
      add_quad(x0, y, z0,
               x1, y, z0,
               x1, y, z1,
               x0, y, z1,
               r, g, b);

      // Side faces where neighbour is lower (classic stepped look)
      // -X
      int hx = map.height_at(x - 1, z);
      if (h > hx) {
        float yb = hx * hs;
        float side_r = r * 0.7f, side_g = g * 0.7f, side_b = b * 0.7f;
        add_quad(x0, yb, z0,
                 x0, yb, z1,
                 x0, y,  z1,
                 x0, y,  z0,
                 side_r, side_g, side_b);
      }
      // +X
      hx = map.height_at(x + 1, z);
      if (h > hx) {
        float yb = hx * hs;
        float side_r = r * 0.7f, side_g = g * 0.7f, side_b = b * 0.7f;
        add_quad(x1, yb, z1,
                 x1, yb, z0,
                 x1, y,  z0,
                 x1, y,  z1,
                 side_r, side_g, side_b);
      }
      // -Z
      int hz = map.height_at(x, z - 1);
      if (h > hz) {
        float yb = hz * hs;
        float side_r = r * 0.65f, side_g = g * 0.65f, side_b = b * 0.65f;
        add_quad(x1, yb, z0,
                 x0, yb, z0,
                 x0, y,  z0,
                 x1, y,  z0,
                 side_r, side_g, side_b);
      }
      // +Z
      hz = map.height_at(x, z + 1);
      if (h > hz) {
        float yb = hz * hs;
        float side_r = r * 0.65f, side_g = g * 0.65f, side_b = b * 0.65f;
        add_quad(x0, yb, z1,
                 x1, yb, z1,
                 x1, y,  z1,
                 x0, y,  z1,
                 side_r, side_g, side_b);
      }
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

  // position
  gl::EnableVertexAttribArray(0);
  gl::VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(0));
  // color
  gl::EnableVertexAttribArray(1);
  gl::VertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(3 * sizeof(float)));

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
