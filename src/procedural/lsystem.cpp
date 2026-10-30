// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#include "procedural/lsystem.hpp"
#include "render/gl_loader.hpp"

#include <stack>
#include <cmath>
#include <algorithm>
#include <vector>

namespace axioth {

namespace {
  constexpr float kPi = 3.14159265358979323846f;
  float to_rad(float d) { return d * (kPi / 180.0f); }

  struct Turtle {
    float x = 0, y = 0, z = 0;
    // Heading as three orthonormal axes: H (forward), L (left), U (up)
    float hx = 0, hy = 1, hz = 0;
    float lx = -1, ly = 0, lz = 0;
    float ux = 0, uy = 0, uz = 1;
    float length = 1.0f;
    float radius = 0.2f;
    int depth = 0;
    int parent = -1;
  };

  void normalize3(float& x, float& y, float& z) {
    float len = std::sqrt(x*x + y*y + z*z);
    if (len > 1e-8f) { x /= len; y /= len; z /= len; }
  }

  // Rotate around axis (ax,ay,az) by angle radians – Rodrigues
  void rot_around(float& vx, float& vy, float& vz,
                  float ax, float ay, float az, float ang) {
    float c = std::cos(ang), s = std::sin(ang);
    float dot = vx*ax + vy*ay + vz*az;
    float cx = ay*vz - az*vy;
    float cy = az*vx - ax*vz;
    float cz = ax*vy - ay*vx;
    vx = vx * c + cx * s + ax * dot * (1 - c);
    vy = vy * c + cy * s + ay * dot * (1 - c);
    vz = vz * c + cz * s + az * dot * (1 - c);
  }

  void yaw(Turtle& t, float ang) {   // around U
    rot_around(t.hx, t.hy, t.hz, t.ux, t.uy, t.uz, ang);
    rot_around(t.lx, t.ly, t.lz, t.ux, t.uy, t.uz, ang);
  }
  void pitch(Turtle& t, float ang) { // around L
    rot_around(t.hx, t.hy, t.hz, t.lx, t.ly, t.lz, ang);
    rot_around(t.ux, t.uy, t.uz, t.lx, t.ly, t.lz, ang);
  }
  void roll(Turtle& t, float ang) {  // around H
    rot_around(t.lx, t.ly, t.lz, t.hx, t.hy, t.hz, ang);
    rot_around(t.ux, t.uy, t.uz, t.hx, t.hy, t.hz, ang);
  }
}

std::vector<Segment> derive_tree(const LSystemParams& params,
                                 float root_x, float root_y, float root_z) {
  // Build string by repeated substitution (classic deterministic L-system)
  // Rule set chosen for a recognisable 3D tree with the classic CGI feel.
  std::string current = params.axiom;
  for (int i = 0; i < params.iterations; ++i) {
    std::string next;
    next.reserve(current.size() * 4);
    for (char c : current) {
      if (c == 'F') {
        // F → FF-[-F+F+F]+[+F-F-F]  (common 3D-ish rule)
        // Slightly simplified / classic:
        next += "F[+F]F[-F]F";
      } else {
        next += c;
      }
    }
    current = std::move(next);
  }

  std::vector<Segment> segs;
  std::stack<Turtle> stk;
  Turtle t;
  t.x = root_x; t.y = root_y; t.z = root_z;
  t.length = params.length;
  t.radius = params.radius;
  t.depth = 0;
  t.parent = -1;

  const float ang = to_rad(params.angle_deg);

  for (char c : current) {
    switch (c) {
      case 'F': {
        Segment s;
        s.ox = t.x; s.oy = t.y; s.oz = t.z;
        s.dx = t.hx; s.dy = t.hy; s.dz = t.hz;
        s.length = t.length;
        s.radius0 = t.radius;
        s.radius1 = t.radius * params.radius_falloff;
        s.depth = t.depth;
        s.parent = t.parent;
        int my_idx = static_cast<int>(segs.size());
        segs.push_back(s);

        t.x += t.hx * t.length;
        t.y += t.hy * t.length;
        t.z += t.hz * t.length;
        t.length *= params.length_falloff;
        t.radius *= params.radius_falloff;
        t.depth += 1;
        t.parent = my_idx;
        break;
      }
      case '+': yaw(t,  ang); break;
      case '-': yaw(t, -ang); break;
      case '&': pitch(t,  ang); break;
      case '^': pitch(t, -ang); break;
      case '\\': roll(t,  ang); break;
      case '/': roll(t, -ang); break;
      case '|': yaw(t, kPi); break;
      case '[': stk.push(t); break;
      case ']':
        if (!stk.empty()) { t = stk.top(); stk.pop(); }
        break;
      default: break;
    }
  }

  return segs;
}

void TreeMesh::build(const std::vector<Segment>& segs,
                     float cr, float cg, float cb,
                     int sides) {
  destroy();
  if (segs.empty()) return;

  struct Vertex {
    float x, y, z;
    float nx, ny, nz;
    float r, g, b;
  };

  std::vector<Vertex> verts;
  std::vector<unsigned> indices;

  auto add_cylinder = [&](const Segment& s) {
    // Build a local frame: H = direction, find arbitrary right/up
    float hx = s.dx, hy = s.dy, hz = s.dz;
    float rx, ry, rz;
    if (std::fabs(hy) < 0.9f) {
      // cross(H, world_up)
      rx = hz; ry = 0.0f; rz = -hx;
    } else {
      // cross(H, world_right)
      rx = 0.0f; ry = -hz; rz = hy;
    }
    float rlen = std::sqrt(rx*rx + ry*ry + rz*rz);
    if (rlen > 1e-8f) { rx /= rlen; ry /= rlen; rz /= rlen; }
    // U = H × R
    float ux = hy * rz - hz * ry;
    float uy = hz * rx - hx * rz;
    float uz = hx * ry - hy * rx;

    unsigned base = static_cast<unsigned>(verts.size());
    for (int i = 0; i < sides; ++i) {
      float a0 = (i / static_cast<float>(sides)) * 2.0f * kPi;
      float a1 = ((i + 1) / static_cast<float>(sides)) * 2.0f * kPi;
      float c0 = std::cos(a0), s0 = std::sin(a0);
      float c1 = std::cos(a1), s1 = std::sin(a1);

      // base ring
      float bx0 = s.ox + (rx * c0 + ux * s0) * s.radius0;
      float by0 = s.oy + (ry * c0 + uy * s0) * s.radius0;
      float bz0 = s.oz + (rz * c0 + uz * s0) * s.radius0;
      float bx1 = s.ox + (rx * c1 + ux * s1) * s.radius0;
      float by1 = s.oy + (ry * c1 + uy * s1) * s.radius0;
      float bz1 = s.oz + (rz * c1 + uz * s1) * s.radius0;

      // tip ring
      float tx = s.ox + hx * s.length;
      float ty = s.oy + hy * s.length;
      float tz = s.oz + hz * s.length;
      float tx0 = tx + (rx * c0 + ux * s0) * s.radius1;
      float ty0 = ty + (ry * c0 + uy * s0) * s.radius1;
      float tz0 = tz + (rz * c0 + uz * s0) * s.radius1;
      float tx1 = tx + (rx * c1 + ux * s1) * s.radius1;
      float ty1 = ty + (ry * c1 + uy * s1) * s.radius1;
      float tz1 = tz + (rz * c1 + uz * s1) * s.radius1;

      // normals roughly outward
      float nx0 = rx * c0 + ux * s0;
      float ny0 = ry * c0 + uy * s0;
      float nz0 = rz * c0 + uz * s0;
      float nx1 = rx * c1 + ux * s1;
      float ny1 = ry * c1 + uy * s1;
      float nz1 = rz * c1 + uz * s1;

      // slight depth-based darkening
      float shade = 1.0f - s.depth * 0.06f;
      if (shade < 0.4f) shade = 0.4f;
      float r = cr * shade, g = cg * shade, b = cb * shade;

      unsigned v = static_cast<unsigned>(verts.size());
      verts.push_back({bx0, by0, bz0, nx0, ny0, nz0, r, g, b});
      verts.push_back({bx1, by1, bz1, nx1, ny1, nz1, r, g, b});
      verts.push_back({tx1, ty1, tz1, nx1, ny1, nz1, r, g, b});
      verts.push_back({tx0, ty0, tz0, nx0, ny0, nz0, r, g, b});
      indices.push_back(v + 0);
      indices.push_back(v + 1);
      indices.push_back(v + 2);
      indices.push_back(v + 0);
      indices.push_back(v + 2);
      indices.push_back(v + 3);
    }
    (void)base;
  };

  for (const auto& s : segs)
    add_cylinder(s);

  index_count = static_cast<int>(indices.size());
  if (index_count == 0) return;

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

void TreeMesh::destroy() {
  if (vao) { gl::DeleteVertexArrays(1, &vao); vao = 0; }
  if (vbo) { gl::DeleteBuffers(1, &vbo); vbo = 0; }
  if (ebo) { gl::DeleteBuffers(1, &ebo); ebo = 0; }
  index_count = 0;
}

void TreeMesh::draw() const {
  if (!vao || index_count == 0) return;
  gl::BindVertexArray(vao);
  gl::DrawElements(GL_TRIANGLES, index_count, GL_UNSIGNED_INT, nullptr);
  gl::BindVertexArray(0);
}

} // namespace axioth
