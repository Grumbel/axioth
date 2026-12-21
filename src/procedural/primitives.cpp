// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#include "procedural/primitives.hpp"
#include "world/heightmap.hpp"
#include "render/gl_loader.hpp"

#include <glm/glm.hpp>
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
  glm::vec2 low{b.verts.front().x, b.verts.front().z}, high = low;
  for (const auto& v : b.verts) {
    low = glm::min(low, glm::vec2{v.x, v.z});
    high = glm::max(high, glm::vec2{v.x, v.z});
  }
  m.center_x = (low.x+high.x)*0.5f;
  m.center_z = (low.y+high.y)*0.5f;
  m.radius = glm::length(high-low)*0.5f;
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

namespace {

// Extrude a polygonal annulus along local X. Half a turn makes a tunnel
// shell, a full turn makes a gate. Keep both surfaces for inside views.
void arch(MeshBuilder& mesh, glm::vec3 center, float yaw_deg, float half_length,
          float inner, float outer, glm::vec3 color, bool full = false) {
  using glm::vec3;
  float yaw = to_rad(yaw_deg);
  vec3 axis{std::cos(yaw), 0, std::sin(yaw)};
  vec3 side{-axis.z, 0, axis.x};
  vec3 end = axis * half_length;
  auto radial = [&](int i) {
    float a = (i % 32) * kPi / 16;
    return side * std::cos(a) + vec3{0, std::sin(a), 0};
  };
  auto quad = [&](vec3 a, vec3 b, vec3 c, vec3 d) {
    vec3 n = glm::normalize(glm::cross(b-a, c-a));
    unsigned k = static_cast<unsigned>(mesh.verts.size());
    for (vec3 p : {a,b,c,d}) {
      p += center;
      mesh.verts.push_back({p.x,p.y,p.z, n.x,n.y,n.z, color.r,color.g,color.b});
    }
    mesh.indices.insert(mesh.indices.end(), {k,k+1,k+2,k,k+2,k+3});
  };
  for (int i = 0; i < (full ? 32 : 16); ++i) {
    vec3 a = radial(i), b = radial(i+1);
    vec3 ia = a*inner, ib = b*inner, oa = a*outer, ob = b*outer;
    quad(oa-end, oa+end, ob+end, ob-end);
    quad(ib-end, ib+end, ia+end, ia-end);
    quad(ia+end, ib+end, ob+end, oa+end);
    quad(oa-end, ob-end, ib-end, ia-end);
  }
}

} // namespace

PrimMesh PrimMesh::tunnel_segment(float x, float y, float z,
                                  float length, float radius, float yaw_deg) {
  MeshBuilder mb;
  const float half = length * 0.5f;
  const glm::vec3 center{x, y, z};
  // Space between panels lets strips of sky show through the vault.
  arch(mb, center, yaw_deg, half*0.82f, radius, radius+0.22f, {0.16f,0.22f,0.48f});
  arch(mb, center, yaw_deg, half*0.13f, radius-0.26f, radius+0.41f, {0.45f,0.15f,0.60f});
  arch(mb, center, yaw_deg, half*0.045f, radius-0.31f, radius+0.46f, {0.42f,1.9f,2.1f});
  mb.add_box_yaw(x,y-0.18f,z, half,0.21f,radius+0.35f, yaw_deg, 0.12f,0.12f,0.32f);
  for (float side : {-1.0f,1.0f}) {
    float dx = 0, dz = side * radius*0.79f;
    rot_y(dx, dz, to_rad(yaw_deg));
    mb.add_box_yaw(x+dx,y+0.06f,z+dz, half,0.05f,0.10f, yaw_deg, 0.2f,1.3f,1.8f);
  }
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
  const glm::vec3 center{x,y,z};
  arch(mb, center, yaw_deg, 0.38f, radius, radius+0.14f, {0.26f,2.2f,2.2f}, true);
  arch(mb, center, yaw_deg, 0.56f, radius+0.14f, radius+0.64f, {0.36f,0.12f,0.68f}, true);
  arch(mb, center, yaw_deg, 0.26f, radius+0.64f, radius+0.77f, {2.4f,0.28f,1.6f}, true);
  for (int i = 0; i < 16; ++i) {
    float a = i * kPi/8;
    float dx = 0, dz = std::cos(a)*(radius+0.50f);
    rot_y(dx, dz, to_rad(yaw_deg));
    mb.add_box_yaw(x+dx, y+std::sin(a)*(radius+0.50f), z+dz,
                   0.63f,0.13f,0.13f, yaw_deg, 2.2f,1.5f,0.44f);
  }
  return from_builder(mb);
}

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

} // namespace axioth
