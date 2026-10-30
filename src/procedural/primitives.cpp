// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#include "procedural/primitives.hpp"
#include "render/gl_loader.hpp"

#include <vector>
#include <cmath>

namespace axioth {

void PrimMesh::destroy() {
  if (vao) { gl::DeleteVertexArrays(1, &vao); vao = 0; }
  if (vbo) { gl::DeleteBuffers(1, &vbo); vbo = 0; }
  if (ebo) { gl::DeleteBuffers(1, &ebo); ebo = 0; }
  index_count = 0;
}

void PrimMesh::draw() const {
  if (!vao || index_count == 0) return;
  gl::BindVertexArray(vao);
  gl::DrawElements(GL_TRIANGLES, index_count, GL_UNSIGNED_INT, nullptr);
  gl::BindVertexArray(0);
}

PrimMesh PrimMesh::box(float cx, float cy, float cz,
                       float hx, float hy, float hz,
                       float r, float g, float b) {
  struct V { float x,y,z, nx,ny,nz, r,g,b; };
  // 6 faces, 4 verts each, flat normals
  const float n[6][3] = {
    {0,0,1},{0,0,-1},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0}
  };
  // face corners relative (in hx/hy/hz units)
  const int faces[6][4][3] = {
    {{1,1,1},{-1,1,1},{-1,-1,1},{1,-1,1}},     // +Z
    {{-1,1,-1},{1,1,-1},{1,-1,-1},{-1,-1,-1}}, // -Z
    {{1,1,-1},{1,1,1},{1,-1,1},{1,-1,-1}},     // +X
    {{-1,1,1},{-1,1,-1},{-1,-1,-1},{-1,-1,1}}, // -X
    {{-1,1,-1},{-1,1,1},{1,1,1},{1,1,-1}},     // +Y
    {{-1,-1,1},{-1,-1,-1},{1,-1,-1},{1,-1,1}}, // -Y
  };

  std::vector<V> verts;
  std::vector<unsigned> idx;
  for (int f = 0; f < 6; ++f) {
    unsigned base = static_cast<unsigned>(verts.size());
    for (int i = 0; i < 4; ++i) {
      float px = cx + faces[f][i][0] * hx;
      float py = cy + faces[f][i][1] * hy;
      float pz = cz + faces[f][i][2] * hz;
      verts.push_back({px, py, pz, n[f][0], n[f][1], n[f][2], r, g, b});
    }
    idx.push_back(base+0); idx.push_back(base+1); idx.push_back(base+2);
    idx.push_back(base+0); idx.push_back(base+2); idx.push_back(base+3);
  }

  PrimMesh m;
  m.index_count = static_cast<int>(idx.size());
  gl::GenVertexArrays(1, &m.vao);
  gl::GenBuffers(1, &m.vbo);
  gl::GenBuffers(1, &m.ebo);
  gl::BindVertexArray(m.vao);
  gl::BindBuffer(GL_ARRAY_BUFFER, m.vbo);
  gl::BufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(verts.size()*sizeof(V)), verts.data(), GL_STATIC_DRAW);
  gl::BindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.ebo);
  gl::BufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(idx.size()*sizeof(unsigned)), idx.data(), GL_STATIC_DRAW);
  GLsizei stride = sizeof(V);
  gl::EnableVertexAttribArray(0);
  gl::VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(0));
  gl::EnableVertexAttribArray(1);
  gl::VertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(3*sizeof(float)));
  gl::EnableVertexAttribArray(2);
  gl::VertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(6*sizeof(float)));
  gl::BindVertexArray(0);
  return m;
}

PrimMesh PrimMesh::robot(float x, float base_y, float z, float scale,
                         float r, float g, float b) {
  // Build as one combined mesh: body, head, legs, arms
  struct V { float x,y,z, nx,ny,nz, r,g,b; };
  std::vector<V> verts;
  std::vector<unsigned> idx;

  auto add_box = [&](float cx, float cy, float cz, float hx, float hy, float hz,
                     float cr, float cg, float cb) {
    const float n[6][3] = {{0,0,1},{0,0,-1},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0}};
    const int faces[6][4][3] = {
      {{1,1,1},{-1,1,1},{-1,-1,1},{1,-1,1}},
      {{-1,1,-1},{1,1,-1},{1,-1,-1},{-1,-1,-1}},
      {{1,1,-1},{1,1,1},{1,-1,1},{1,-1,-1}},
      {{-1,1,1},{-1,1,-1},{-1,-1,-1},{-1,-1,1}},
      {{-1,1,-1},{-1,1,1},{1,1,1},{1,1,-1}},
      {{-1,-1,1},{-1,-1,-1},{1,-1,-1},{1,-1,1}},
    };
    for (int f = 0; f < 6; ++f) {
      unsigned base = static_cast<unsigned>(verts.size());
      for (int i = 0; i < 4; ++i) {
        verts.push_back({
          cx + faces[f][i][0]*hx, cy + faces[f][i][1]*hy, cz + faces[f][i][2]*hz,
          n[f][0], n[f][1], n[f][2], cr, cg, cb});
      }
      idx.push_back(base+0); idx.push_back(base+1); idx.push_back(base+2);
      idx.push_back(base+0); idx.push_back(base+2); idx.push_back(base+3);
    }
  };

  const float s = scale;
  // legs
  add_box(x - 0.35f*s, base_y + 0.55f*s, z, 0.22f*s, 0.55f*s, 0.22f*s, r*0.85f, g*0.85f, b*0.9f);
  add_box(x + 0.35f*s, base_y + 0.55f*s, z, 0.22f*s, 0.55f*s, 0.22f*s, r*0.85f, g*0.85f, b*0.9f);
  // torso
  add_box(x, base_y + 1.5f*s, z, 0.55f*s, 0.55f*s, 0.35f*s, r, g, b);
  // head
  add_box(x, base_y + 2.35f*s, z, 0.32f*s, 0.32f*s, 0.32f*s, r*1.05f, g*1.05f, b*0.9f);
  // arms
  add_box(x - 0.85f*s, base_y + 1.55f*s, z, 0.18f*s, 0.45f*s, 0.18f*s, r*0.9f, g*0.9f, b);
  add_box(x + 0.85f*s, base_y + 1.55f*s, z, 0.18f*s, 0.45f*s, 0.18f*s, r*0.9f, g*0.9f, b);
  // visor strip
  add_box(x, base_y + 2.4f*s, z + 0.28f*s, 0.22f*s, 0.08f*s, 0.06f*s, 0.2f, 0.9f, 1.0f);

  PrimMesh m;
  m.index_count = static_cast<int>(idx.size());
  gl::GenVertexArrays(1, &m.vao);
  gl::GenBuffers(1, &m.vbo);
  gl::GenBuffers(1, &m.ebo);
  gl::BindVertexArray(m.vao);
  gl::BindBuffer(GL_ARRAY_BUFFER, m.vbo);
  gl::BufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(verts.size()*sizeof(V)), verts.data(), GL_STATIC_DRAW);
  gl::BindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.ebo);
  gl::BufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(idx.size()*sizeof(unsigned)), idx.data(), GL_STATIC_DRAW);
  GLsizei stride = sizeof(V);
  gl::EnableVertexAttribArray(0);
  gl::VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(0));
  gl::EnableVertexAttribArray(1);
  gl::VertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(3*sizeof(float)));
  gl::EnableVertexAttribArray(2);
  gl::VertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(6*sizeof(float)));
  gl::BindVertexArray(0);
  return m;
}

} // namespace axioth
