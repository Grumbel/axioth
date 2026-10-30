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
  void cross(float ax, float ay, float az, float bx, float by, float bz,
             float& ox, float& oy, float& oz) {
    ox = ay*bz - az*by; oy = az*bx - ax*bz; oz = ax*by - ay*bx;
  }
  void normalize(float& x, float& y, float& z) {
    float len = std::sqrt(x*x + y*y + z*z);
    if (len > 1e-8f) { x /= len; y /= len; z /= len; }
  }
}

float Heightmap::corner_height(int cx, int cz) const {
  float sum = 0.0f;
  int n = 0;
  auto acc = [&](int x, int z) {
    if (x >= 0 && z >= 0 && x < size_x && z < size_z) {
      sum += static_cast<float>(height_at(x, z));
      ++n;
    }
  };
  acc(cx - 1, cz - 1); acc(cx, cz - 1); acc(cx - 1, cz); acc(cx, cz);
  if (n == 0) return 0.0f;
  return (sum / static_cast<float>(n)) * height_scale;
}

float Heightmap::height_at_world(float wx, float wz) const {
  float gx = wx / cell_size;
  float gz = wz / cell_size;
  int x0 = static_cast<int>(std::floor(gx));
  int z0 = static_cast<int>(std::floor(gz));
  float tx = gx - x0;
  float tz = gz - z0;
  float h00 = corner_height(x0, z0);
  float h10 = corner_height(x0 + 1, z0);
  float h01 = corner_height(x0, z0 + 1);
  float h11 = corner_height(x0 + 1, z0 + 1);
  float h0 = h00 + (h10 - h00) * tx;
  float h1 = h01 + (h11 - h01) * tx;
  return h0 + (h1 - h0) * tz;
}

Heightmap Heightmap::generate_sentinel_like(int size, unsigned seed) {
  Heightmap map;
  map.size_x = size;
  map.size_z = size;
  map.cell_size = 4.0f;
  map.height_scale = 2.0f;
  map.heights.resize(static_cast<size_t>(size * size), 0);

  for (int z = 0; z < size; ++z) {
    for (int x = 0; x < size; ++x) {
      float n = 0.0f, amp = 1.0f, freq = 1.0f / 10.0f;
      for (int o = 0; o < 4; ++o) {
        float fx = x * freq, fz = z * freq;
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

  // Continuous sloping quads, FLAT shaded (unique verts + face normal per tri).
  struct Vertex {
    float x, y, z;
    float nx, ny, nz;
    float r, g, b;
  };

  std::vector<Vertex> verts;
  std::vector<unsigned> indices;

  const float cs = map.cell_size;
  const float max_h = 7.0f;
  const int vx = map.size_x + 1;
  const int vz = map.size_z + 1;

  // Corner positions
  std::vector<float> cy(static_cast<size_t>(vx * vz));
  for (int cz = 0; cz < vz; ++cz)
    for (int cx = 0; cx < vx; ++cx)
      cy[static_cast<size_t>(cz * vx + cx)] = map.corner_height(cx, cz);

  auto cell_color = [&](int x, int z, float& r, float& g, float& b) {
    int h = map.height_at(x, z);
    if (biomes && biomes->size_x == map.size_x && biomes->size_z == map.size_z)
      BiomeGrid::color_for(biomes->at(x, z), h / max_h, r, g, b);
    else {
      float shade = 0.55f + h * 0.05f;
      bool light = ((x + z) & 1) == 0;
      if (light) { r = 0.16f*shade; g = 0.58f*shade; b = 0.68f*shade; }
      else       { r = 0.07f*shade; g = 0.22f*shade; b = 0.32f*shade; }
    }
    // Strong chequer so tiles stay visible under flat shading
    bool light = ((x + z) & 1) == 0;
    float ch = light ? 1.12f : 0.88f;
    r *= ch; g *= ch; b *= ch;
  };

  for (int z = 0; z < map.size_z; ++z) {
    for (int x = 0; x < map.size_x; ++x) {
      float r, g, b;
      cell_color(x, z, r, g, b);

      float x0 = x * cs, z0 = z * cs;
      float x1 = x0 + cs, z1 = z0 + cs;
      float y00 = cy[static_cast<size_t>(z * vx + x)];
      float y10 = cy[static_cast<size_t>(z * vx + (x + 1))];
      float y11 = cy[static_cast<size_t>((z + 1) * vx + (x + 1))];
      float y01 = cy[static_cast<size_t>((z + 1) * vx + x)];

      auto emit_tri = [&](float ax, float ay, float az,
                          float bx, float by, float bz,
                          float cx, float cy, float cz) {
        float e1x = bx-ax, e1y = by-ay, e1z = bz-az;
        float e2x = cx-ax, e2y = cy-ay, e2z = cz-az;
        float nx, ny, nz;
        cross(e1x, e1y, e1z, e2x, e2y, e2z, nx, ny, nz);
        normalize(nx, ny, nz);
        unsigned base = static_cast<unsigned>(verts.size());
        verts.push_back({ax, ay, az, nx, ny, nz, r, g, b});
        verts.push_back({bx, by, bz, nx, ny, nz, r, g, b});
        verts.push_back({cx, cy, cz, nx, ny, nz, r, g, b});
        indices.push_back(base+0);
        indices.push_back(base+1);
        indices.push_back(base+2);
      };

      // Two flat-shaded triangles for the cell quad
      emit_tri(x0, y00, z0,  x1, y10, z0,  x1, y11, z1);
      emit_tri(x0, y00, z0,  x1, y11, z1,  x0, y01, z1);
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
