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
        freq *= 2.1f;
      }
      int h = std::clamp(static_cast<int>(std::floor(n * 9.0f)), 0, 8);
      float dx = (x - size * 0.5f) / (size * 0.5f);
      float dz = (z - size * 0.5f) / (size * 0.5f);
      if (std::sqrt(dx*dx + dz*dz) < 0.35f) h = std::max(h, 3);
      map.heights[static_cast<size_t>(z * size + x)] = h;
    }
  }
  return map;
}

void HeightmapMesh::build(const Heightmap& map, const BiomeGrid* biomes) {
  destroy();

  // Continuous heightfield:
  // - vertices on the (size_x+1) × (size_z+1) corner grid
  // - each cell is one quad with four corner heights (slopes, not blocks)
  struct Vertex {
    float x, y, z;
    float nx, ny, nz;
    float r, g, b;
  };

  const int vx = map.size_x + 1;
  const int vz = map.size_z + 1;
  const float cs = map.cell_size;
  const float max_h = 8.0f;

  std::vector<Vertex> verts(static_cast<size_t>(vx * vz));
  std::vector<unsigned> indices;
  indices.reserve(static_cast<size_t>(map.size_x * map.size_z * 6));

  // Position + colour per corner (colour from dominant / average cell)
  for (int cz = 0; cz < vz; ++cz) {
    for (int cx = 0; cx < vx; ++cx) {
      float y = map.corner_height(cx, cz);
      float wx = cx * cs;
      float wz = cz * cs;

      // Colour: average of touching cells' biome colours
      float r = 0, g = 0, b = 0;
      int n = 0;
      auto acc_cell = [&](int x, int z) {
        if (x < 0 || z < 0 || x >= map.size_x || z >= map.size_z) return;
        float cr, cg, cb;
        int h = map.height_at(x, z);
        if (biomes && biomes->size_x == map.size_x && biomes->size_z == map.size_z) {
          BiomeGrid::color_for(biomes->at(x, z), h / max_h, cr, cg, cb);
          bool light = ((x + z) & 1) == 0;
          float ch = light ? 1.04f : 0.96f;
          cr *= ch; cg *= ch; cb *= ch;
        } else {
          float shade = 0.55f + h * 0.045f;
          bool light = ((x + z) & 1) == 0;
          if (light) { cr = 0.16f*shade; cg = 0.58f*shade; cb = 0.68f*shade; }
          else       { cr = 0.07f*shade; cg = 0.22f*shade; cb = 0.32f*shade; }
        }
        r += cr; g += cg; b += cb;
        ++n;
      };
      acc_cell(cx - 1, cz - 1);
      acc_cell(cx,     cz - 1);
      acc_cell(cx - 1, cz);
      acc_cell(cx,     cz);
      if (n > 0) { r /= n; g /= n; b /= n; }
      else { r = g = b = 0.2f; }

      verts[static_cast<size_t>(cz * vx + cx)] = {
        wx, y, wz, 0, 1, 0, r, g, b
      };
    }
  }

  // Normals from neighbouring quads (accumulate then normalize)
  std::vector<float> nx(static_cast<size_t>(vx * vz), 0.0f);
  std::vector<float> ny(static_cast<size_t>(vx * vz), 0.0f);
  std::vector<float> nz(static_cast<size_t>(vx * vz), 0.0f);

  auto vid = [&](int cx, int cz) -> unsigned {
    return static_cast<unsigned>(cz * vx + cx);
  };

  for (int z = 0; z < map.size_z; ++z) {
    for (int x = 0; x < map.size_x; ++x) {
      unsigned i00 = vid(x,     z);
      unsigned i10 = vid(x + 1, z);
      unsigned i11 = vid(x + 1, z + 1);
      unsigned i01 = vid(x,     z + 1);

      // two triangles: 00-10-11 and 00-11-01
      auto add_tri = [&](unsigned a, unsigned b, unsigned c) {
        float e1x = verts[b].x - verts[a].x;
        float e1y = verts[b].y - verts[a].y;
        float e1z = verts[b].z - verts[a].z;
        float e2x = verts[c].x - verts[a].x;
        float e2y = verts[c].y - verts[a].y;
        float e2z = verts[c].z - verts[a].z;
        float fx, fy, fz;
        cross(e1x, e1y, e1z, e2x, e2y, e2z, fx, fy, fz);
        nx[a] += fx; ny[a] += fy; nz[a] += fz;
        nx[b] += fx; ny[b] += fy; nz[b] += fz;
        nx[c] += fx; ny[c] += fy; nz[c] += fz;
        indices.push_back(a);
        indices.push_back(b);
        indices.push_back(c);
      };
      add_tri(i00, i10, i11);
      add_tri(i00, i11, i01);
    }
  }

  for (size_t i = 0; i < verts.size(); ++i) {
    float x = nx[i], y = ny[i], z = nz[i];
    normalize(x, y, z);
    verts[i].nx = x;
    verts[i].ny = y;
    verts[i].nz = z;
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
