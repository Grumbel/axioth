// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#include "procedural/primitives.hpp"
#include "world/heightmap.hpp"
#include "render/gl_loader.hpp"

#include <cmath>
#include <algorithm>

namespace axioth {

namespace {
  constexpr float kPi = 3.14159265358979323846f;
  float to_rad(float d) { return d * (kPi / 180.0f); }

  void rot_y(float& x, float& z, float yaw) {
    float c = std::cos(yaw), s = std::sin(yaw);
    float nx = x * c - z * s;
    float nz = x * s + z * c;
    x = nx; z = nz;
  }
}

void MeshBuilder::add_box(float cx, float cy, float cz,
                          float hx, float hy, float hz,
                          float r, float g, float b) {
  const float n[6][3] = {
    {0,0,1},{0,0,-1},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0}
  };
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
        cx + faces[f][i][0] * hx,
        cy + faces[f][i][1] * hy,
        cz + faces[f][i][2] * hz,
        n[f][0], n[f][1], n[f][2], r, g, b});
    }
    indices.push_back(base+0); indices.push_back(base+1); indices.push_back(base+2);
    indices.push_back(base+0); indices.push_back(base+2); indices.push_back(base+3);
  }
}

void MeshBuilder::add_box_yaw(float cx, float cy, float cz,
                              float hx, float hy, float hz,
                              float yaw_deg,
                              float r, float g, float b) {
  float yaw = to_rad(yaw_deg);
  const int faces[6][4][3] = {
    {{1,1,1},{-1,1,1},{-1,-1,1},{1,-1,1}},
    {{-1,1,-1},{1,1,-1},{1,-1,-1},{-1,-1,-1}},
    {{1,1,-1},{1,1,1},{1,-1,1},{1,-1,-1}},
    {{-1,1,1},{-1,1,-1},{-1,-1,-1},{-1,-1,1}},
    {{-1,1,-1},{-1,1,1},{1,1,1},{1,1,-1}},
    {{-1,-1,1},{-1,-1,-1},{1,-1,-1},{1,-1,1}},
  };
  const float ln[6][3] = {
    {0,0,1},{0,0,-1},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0}
  };
  for (int f = 0; f < 6; ++f) {
    unsigned base = static_cast<unsigned>(verts.size());
    float nx = ln[f][0], ny = ln[f][1], nz = ln[f][2];
    rot_y(nx, nz, yaw);
    for (int i = 0; i < 4; ++i) {
      float px = faces[f][i][0] * hx;
      float py = faces[f][i][1] * hy;
      float pz = faces[f][i][2] * hz;
      rot_y(px, pz, yaw);
      verts.push_back({cx+px, cy+py, cz+pz, nx, ny, nz, r, g, b});
    }
    indices.push_back(base+0); indices.push_back(base+1); indices.push_back(base+2);
    indices.push_back(base+0); indices.push_back(base+2); indices.push_back(base+3);
  }
}

void MeshBuilder::add_wedge(float cx, float cy, float cz,
                            float hx, float hy, float hz,
                            float yaw_deg,
                            float r, float g, float b) {
  // Prism: bottom quad, two sloping tops meeting at ridge along X
  float yaw = to_rad(yaw_deg);
  auto emit = [&](float ax, float ay, float az,
                  float bx, float by, float bz,
                  float cx_, float cy_, float cz_) {
    float e1x = bx-ax, e1y = by-ay, e1z = bz-az;
    float e2x = cx_-ax, e2y = cy_-ay, e2z = cz_-az;
    float nx = e1y*e2z - e1z*e2y;
    float ny = e1z*e2x - e1x*e2z;
    float nz = e1x*e2y - e1y*e2x;
    float len = std::sqrt(nx*nx+ny*ny+nz*nz);
    if (len > 1e-8f) { nx/=len; ny/=len; nz/=len; }
    auto put = [&](float x, float y, float z) {
      rot_y(x, z, yaw);
      verts.push_back({cx+x, cy+y, cz+z, nx, ny, nz, r, g, b});
    };
    unsigned base = static_cast<unsigned>(verts.size());
    // rotate normals too for consistency
    float rnx = nx, rny = ny, rnz = nz;
    rot_y(rnx, rnz, yaw);
    auto putn = [&](float x, float y, float z) {
      float px = x, py = y, pz = z;
      rot_y(px, pz, yaw);
      verts.push_back({cx+px, cy+py, cz+pz, rnx, rny, rnz, r, g, b});
    };
    putn(ax,ay,az); putn(bx,by,bz); putn(cx_,cy_,cz_);
    indices.push_back(base+0); indices.push_back(base+1); indices.push_back(base+2);
  };
  // bottom
  emit(-hx, -hy, -hz,  hx, -hy, -hz,  hx, -hy,  hz);
  emit(-hx, -hy, -hz,  hx, -hy,  hz, -hx, -hy,  hz);
  // front slope (+Z) and back (-Z) meet at top ridge
  emit(-hx, -hy,  hz,  hx, -hy,  hz,  0,  hy, 0);
  emit( hx, -hy, -hz, -hx, -hy, -hz,  0,  hy, 0);
  // ends
  emit(-hx, -hy, -hz, -hx, -hy,  hz,  0,  hy, 0);
  emit( hx, -hy,  hz,  hx, -hy, -hz,  0,  hy, 0);
}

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

PrimMesh PrimMesh::from_builder(const MeshBuilder& b) {
  PrimMesh m;
  m.index_count = static_cast<int>(b.indices.size());
  if (m.index_count == 0) return m;
  gl::GenVertexArrays(1, &m.vao);
  gl::GenBuffers(1, &m.vbo);
  gl::GenBuffers(1, &m.ebo);
  gl::BindVertexArray(m.vao);
  gl::BindBuffer(GL_ARRAY_BUFFER, m.vbo);
  gl::BufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(b.verts.size() * sizeof(MeshBuilder::V)),
                 b.verts.data(), GL_STATIC_DRAW);
  gl::BindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.ebo);
  gl::BufferData(GL_ELEMENT_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(b.indices.size() * sizeof(unsigned)),
                 b.indices.data(), GL_STATIC_DRAW);
  GLsizei stride = sizeof(MeshBuilder::V);
  gl::EnableVertexAttribArray(0);
  gl::VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(0));
  gl::EnableVertexAttribArray(1);
  gl::VertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(3*sizeof(float)));
  gl::EnableVertexAttribArray(2);
  gl::VertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(6*sizeof(float)));
  gl::BindVertexArray(0);
  return m;
}

PrimMesh PrimMesh::box(float cx, float cy, float cz,
                       float hx, float hy, float hz,
                       float r, float g, float b) {
  MeshBuilder mb;
  mb.add_box(cx, cy, cz, hx, hy, hz, r, g, b);
  return from_builder(mb);
}

PrimMesh PrimMesh::robot(float x, float base_y, float z, float scale,
                         float r, float g, float b) {
  MeshBuilder mb;
  const float s = scale;
  mb.add_box(x - 0.35f*s, base_y + 0.55f*s, z, 0.22f*s, 0.55f*s, 0.22f*s, r*0.85f, g*0.85f, b*0.9f);
  mb.add_box(x + 0.35f*s, base_y + 0.55f*s, z, 0.22f*s, 0.55f*s, 0.22f*s, r*0.85f, g*0.85f, b*0.9f);
  mb.add_box(x, base_y + 1.5f*s, z, 0.55f*s, 0.55f*s, 0.35f*s, r, g, b);
  mb.add_box(x, base_y + 2.35f*s, z, 0.32f*s, 0.32f*s, 0.32f*s, r*1.05f, g*1.05f, b*0.9f);
  mb.add_box(x - 0.85f*s, base_y + 1.55f*s, z, 0.18f*s, 0.45f*s, 0.18f*s, r*0.9f, g*0.9f, b);
  mb.add_box(x + 0.85f*s, base_y + 1.55f*s, z, 0.18f*s, 0.45f*s, 0.18f*s, r*0.9f, g*0.9f, b);
  mb.add_box(x, base_y + 2.4f*s, z + 0.28f*s, 0.22f*s, 0.08f*s, 0.06f*s, 0.2f, 0.9f, 1.0f);
  return from_builder(mb);
}

PrimMesh PrimMesh::tank(float x, float base_y, float z, float yaw_deg, float scale) {
  MeshBuilder mb;
  const float s = scale;
  // hull
  mb.add_box_yaw(x, base_y + 0.45f*s, z, 1.4f*s, 0.35f*s, 0.9f*s, yaw_deg, 0.15f, 0.55f, 0.7f);
  // deck
  mb.add_box_yaw(x, base_y + 0.85f*s, z, 1.1f*s, 0.12f*s, 0.7f*s, yaw_deg, 0.2f, 0.65f, 0.8f);
  // turret
  mb.add_box_yaw(x, base_y + 1.25f*s, z, 0.55f*s, 0.28f*s, 0.55f*s, yaw_deg, 0.25f, 0.7f, 0.85f);
  // barrel
  mb.add_box_yaw(x + 0.9f*s * std::cos(to_rad(yaw_deg)),
                 base_y + 1.3f*s,
                 z + 0.9f*s * std::sin(to_rad(yaw_deg)),
                 0.7f*s, 0.08f*s, 0.08f*s, yaw_deg, 0.9f, 0.95f, 1.0f);
  // treads (side strips)
  mb.add_box_yaw(x, base_y + 0.25f*s, z, 1.5f*s, 0.22f*s, 1.05f*s, yaw_deg, 0.08f, 0.25f, 0.35f);
  // neon edge accents
  mb.add_box_yaw(x, base_y + 0.7f*s, z, 1.42f*s, 0.04f*s, 0.92f*s, yaw_deg, 0.3f, 0.95f, 1.0f);
  return from_builder(mb);
}

PrimMesh PrimMesh::tunnel_segment(float x, float y, float z,
                                  float length, float radius,
                                  float yaw_deg) {
  MeshBuilder mb;
  // U-shaped cross-section extruded along local +X
  const int segs = 8;
  const float half = length * 0.5f;
  // floor
  mb.add_box_yaw(x, y, z, half, 0.15f, radius * 1.1f, yaw_deg, 0.12f, 0.35f, 0.45f);
  // walls + arched ceiling as stepped boxes
  for (int i = 0; i <= segs; ++i) {
    float a0 = kPi * (i / static_cast<float>(segs)); // 0..pi
    float px = 0.0f;
    float py = std::sin(a0) * radius;
    float pz = std::cos(a0) * radius;
    // block along arch
    mb.add_box_yaw(x, y + py + 0.2f, z, half, 0.18f, 0.22f, yaw_deg,
                   0.1f + 0.05f * (i % 2), 0.4f, 0.55f);
  }
  // neon strips along floor edges
  mb.add_box_yaw(x, y + 0.2f, z, half, 0.05f, radius * 1.05f, yaw_deg, 0.2f, 0.9f, 1.0f);
  return from_builder(mb);
}

PrimMesh PrimMesh::beacon_tower(float x, float base_y, float z, float height) {
  MeshBuilder mb;
  float h = height;
  // shaft
  mb.add_box(x, base_y + h * 0.5f, z, 0.25f, h * 0.5f, 0.25f, 0.3f, 0.35f, 0.4f);
  // cross beams
  for (float t = 0.25f; t < 1.0f; t += 0.25f) {
    mb.add_box(x, base_y + h * t, z, 0.7f, 0.08f, 0.08f, 0.4f, 0.45f, 0.5f);
    mb.add_box(x, base_y + h * t, z, 0.08f, 0.08f, 0.7f, 0.4f, 0.45f, 0.5f);
  }
  // beacon light box on top
  mb.add_box(x, base_y + h + 0.4f, z, 0.4f, 0.4f, 0.4f, 1.0f, 0.4f, 0.2f);
  mb.add_box(x, base_y + h + 0.9f, z, 0.15f, 0.15f, 0.15f, 1.0f, 0.9f, 0.3f);
  return from_builder(mb);
}

PrimMesh PrimMesh::crystal(float x, float y, float z, float scale) {
  MeshBuilder mb;
  float s = scale;
  mb.add_box(x, y, z, 0.4f*s, 0.8f*s, 0.4f*s, 0.5f, 0.3f, 0.8f);
  mb.add_wedge(x, y + 1.2f*s, z, 0.45f*s, 0.5f*s, 0.45f*s, 0.0f, 0.7f, 0.4f, 1.0f);
  mb.add_wedge(x, y + 1.2f*s, z, 0.35f*s, 0.4f*s, 0.35f*s, 45.0f, 0.6f, 0.35f, 0.95f);
  mb.add_box(x, y - 0.6f*s, z, 0.55f*s, 0.15f*s, 0.55f*s, 0.3f, 0.25f, 0.45f);
  return from_builder(mb);
}

PrimMesh PrimMesh::portal_ring(float x, float y, float z, float radius, float yaw_deg) {
  MeshBuilder mb;
  const int n = 12;
  for (int i = 0; i < n; ++i) {
    float a = (i / static_cast<float>(n)) * 2.0f * kPi;
    float lx = std::cos(a) * radius;
    float ly = std::sin(a) * radius;
    // local: ring in YZ plane facing +X after yaw
    float px = 0.0f;
    float py = ly;
    float pz = lx;
    float yaw = to_rad(yaw_deg);
    rot_y(px, pz, yaw);
    mb.add_box(x + px, y + py, z + pz, 0.2f, 0.25f, 0.25f,
               0.2f, 0.85f, 0.95f);
  }
  // inner glow plate
  mb.add_box_yaw(x, y, z, 0.08f, radius * 0.7f, radius * 0.7f, yaw_deg, 0.4f, 0.2f, 0.7f);
  return from_builder(mb);
}

} // namespace axioth

void MovingTank::set_pose(float px, float py, float pz, float yaw) {
  if (std::fabs(px - x) > 1e-3f || std::fabs(pz - z) > 1e-3f ||
      std::fabs(py - y) > 1e-3f || std::fabs(yaw - yaw_deg) > 0.5f) {
    dirty = true;
  }
  x = px; y = py; z = pz; yaw_deg = yaw;
}

void MovingTank::update(float dt, const Heightmap* map) {
  path_t += (speed * dt) / std::max(2.0f * (hx + hz), 1.0f);
  if (path_t > 1.0f) path_t -= std::floor(path_t);

  // Rectangular loop: bottom → right → top → left
  float peri = 2.0f * (hx + hz);
  float d = path_t * peri;
  float px, pz, yaw;
  if (d < hx * 2.0f) {
    // bottom edge, +X
    float u = d / (hx * 2.0f);
    px = cx - hx + u * 2.0f * hx;
    pz = cz - hz;
    yaw = 0.0f;
  } else if (d < hx * 2.0f + hz * 2.0f) {
    float u = (d - hx * 2.0f) / (hz * 2.0f);
    px = cx + hx;
    pz = cz - hz + u * 2.0f * hz;
    yaw = 90.0f;
  } else if (d < hx * 4.0f + hz * 2.0f) {
    float u = (d - hx * 2.0f - hz * 2.0f) / (hx * 2.0f);
    px = cx + hx - u * 2.0f * hx;
    pz = cz + hz;
    yaw = 180.0f;
  } else {
    float u = (d - hx * 4.0f - hz * 2.0f) / (hz * 2.0f);
    px = cx - hx;
    pz = cz + hz - u * 2.0f * hz;
    yaw = 270.0f;
  }

  float py = y;
  if (map) {
    py = map->height_at_world(px, pz);
  }
  set_pose(px, py, pz, yaw);

  if (dirty) {
    mesh.destroy();
    mesh = PrimMesh::tank(x, y, z, yaw_deg, scale);
    dirty = false;
  }
}
