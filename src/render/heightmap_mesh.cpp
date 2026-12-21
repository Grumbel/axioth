// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#include "world/heightmap.hpp"
#include "render/environment.hpp"
#include <algorithm>
#include <glm/glm.hpp>

namespace axioth {

void HeightmapMesh::build(const Heightmap& map, const BiomeGrid* biomes) {
  destroy();

  // Continuous sloping quads, FLAT shaded (unique verts + face normal per tri).
  struct Vertex {
    float x, y, z;
    float nx, ny, nz;
    float r, g, b;
  };

  std::vector<Vertex> verts;
  verts.reserve(map.size_x*map.size_z*6);

  const float cs = map.cell_size;
  const float max_h = Heightmap::max_level;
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

  auto cell = [&](int x, int z) {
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
      auto n = glm::normalize(glm::cross(glm::vec3{bx-ax,by-ay,bz-az},
                                         glm::vec3{cx-ax,cy-ay,cz-az}));
      verts.push_back({ax, ay, az, n.x, n.y, n.z, r, g, b});
      verts.push_back({bx, by, bz, n.x, n.y, n.z, r, g, b});
      verts.push_back({cx, cy, cz, n.x, n.y, n.z, r, g, b});
    };

    // Two flat-shaded triangles for the cell quad
    emit_tri(x0, y00, z0,  x1, y11, z1,  x1, y10, z0);
    emit_tri(x0, y00, z0,  x0, y01, z1,  x1, y11, z1);
  };

  constexpr int chunk_size = 16;
  for (int z = 0; z < map.size_z; z += chunk_size) {
    for (int x = 0; x < map.size_x; x += chunk_size) {
      int end_x = std::min(x+chunk_size, map.size_x);
      int end_z = std::min(z+chunk_size, map.size_z);
      int first = static_cast<int>(verts.size());
      for (int j = z; j < end_z; ++j)
        for (int i = x; i < end_x; ++i)
          cell(i,j);
      chunks.push_back({(x+end_x)*cs*0.5f, (z+end_z)*cs*0.5f,
                        cs*chunk_size*0.71f, first, static_cast<int>(verts.size())-first});
    }
  }
  gl::GenVertexArrays(1, &vao);
  gl::GenBuffers(1, &vbo);
  gl::BindVertexArray(vao);
  gl::BindBuffer(GL_ARRAY_BUFFER, vbo);
  gl::BufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(verts.size() * sizeof(Vertex)),
                 verts.data(), GL_STATIC_DRAW);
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
  chunks.clear();
}

void HeightmapMesh::draw(Environment& environment) const {
  gl::BindVertexArray(vao);
  for (const auto& c : chunks)
    if (environment.place(c.x,c.z,c.radius))
      gl::DrawArrays(GL_TRIANGLES, c.first, c.count);
  gl::BindVertexArray(0);
}

} // namespace axioth
