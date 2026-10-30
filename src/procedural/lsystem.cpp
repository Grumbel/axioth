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

  void yaw(Turtle& t, float ang) {
    rot_around(t.hx, t.hy, t.hz, t.ux, t.uy, t.uz, ang);
    rot_around(t.lx, t.ly, t.lz, t.ux, t.uy, t.uz, ang);
  }
  void pitch(Turtle& t, float ang) {
    rot_around(t.hx, t.hy, t.hz, t.lx, t.ly, t.lz, ang);
    rot_around(t.ux, t.uy, t.uz, t.lx, t.ly, t.lz, ang);
  }
  void roll(Turtle& t, float ang) {
    rot_around(t.lx, t.ly, t.lz, t.hx, t.hy, t.hz, ang);
    rot_around(t.ux, t.uy, t.uz, t.hx, t.hy, t.hz, ang);
  }

  unsigned hash_u(unsigned x) {
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
    return x;
  }
}

LSystemParams params_for_species(TreeSpecies s, unsigned variation_seed) {
  LSystemParams p;
  unsigned h = variation_seed;
  auto rnd = [&]() {
    h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; h ^= h >> 16;
    return (h & 0xFFFFu) / 65535.0f;
  };
  float v0 = rnd();
  float v1 = rnd();
  float v2 = rnd();
  float v3 = rnd();

  switch (s) {
    case TreeSpecies::Classic:
      p.axiom = "F";
      // sometimes simpler, sometimes fuller
      p.rule_F = (v0 < 0.35f) ? "F[+F]F[-F]" : "F[+F]F[-F]F";
      p.iterations = 2 + static_cast<int>(v1 * 2.99f); // 2..4
      p.angle_deg = 15.0f + v2 * 18.0f;
      p.length = 0.7f + v3 * 1.4f;           // small shrub → tall
      p.length_falloff = 0.65f + v0 * 0.2f;
      p.radius = 0.10f + v1 * 0.22f;
      p.radius_falloff = 0.55f + v2 * 0.2f;
      break;
    case TreeSpecies::Bushy:
      p.axiom = "F";
      p.rule_F = (v1 < 0.5f) ? "FF[+F][-F][&F]" : "FF[+F][-F][&F][^F]";
      p.iterations = 2 + static_cast<int>(v2 * 2.5f); // 2..4
      p.angle_deg = 25.0f + v0 * 20.0f;
      p.length = 0.5f + v3 * 0.9f;
      p.length_falloff = 0.62f + v1 * 0.15f;
      p.radius = 0.14f + v2 * 0.25f;
      p.radius_falloff = 0.6f + v0 * 0.15f;
      break;
    case TreeSpecies::TallSpire:
      p.axiom = "F";
      p.rule_F = (v0 < 0.4f) ? "F[+F][-F]F" : "FF[+F][-F]";
      p.iterations = 3 + static_cast<int>(v1 * 2.5f); // 3..5
      p.angle_deg = 8.0f + v2 * 14.0f;
      p.length = 1.2f + v3 * 2.0f;            // can be quite tall
      p.length_falloff = 0.78f + v0 * 0.12f;
      p.radius = 0.08f + v1 * 0.14f;
      p.radius_falloff = 0.68f + v2 * 0.12f;
      break;
    case TreeSpecies::Twisted:
      p.axiom = "F";
      p.rule_F = (v2 < 0.45f) ? "F[\\+F][/&F]" : "F[\\+F][/&F]F[^F]";
      p.iterations = 2 + static_cast<int>(v3 * 2.99f);
      p.angle_deg = 18.0f + v0 * 16.0f;
      p.length = 0.8f + v1 * 1.5f;
      p.length_falloff = 0.7f + v2 * 0.12f;
      p.radius = 0.10f + v3 * 0.18f;
      p.radius_falloff = 0.58f + v0 * 0.15f;
      break;
    case TreeSpecies::Fern:
      p.axiom = "X";
      p.rule_X = (v0 < 0.5f) ? "F[+X]F[-X]+X" : "F[+X][-X]F[&X]^X";
      p.rule_F = (v1 < 0.5f) ? "FF" : "F";
      p.iterations = 3 + static_cast<int>(v2 * 2.5f); // 3..5
      p.angle_deg = 20.0f + v3 * 15.0f;
      p.length = 0.4f + v0 * 0.8f;
      p.length_falloff = 0.72f + v1 * 0.12f;
      p.radius = 0.06f + v2 * 0.12f;
      p.radius_falloff = 0.7f + v3 * 0.1f;
      break;
    default:
      break;
  }
  return p;
}

std::vector<Segment> derive_tree(const LSystemParams& params,
                                 float root_x, float root_y, float root_z) {
  std::string current = params.axiom;
  for (int i = 0; i < params.iterations; ++i) {
    std::string next;
    next.reserve(current.size() * 4);
    for (char c : current) {
      if (c == 'F') {
        next += params.rule_F.empty() ? "F" : params.rule_F;
      } else if (c == 'X' && !params.rule_X.empty()) {
        next += params.rule_X;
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

  // Deterministic RNG from root position → unique bends per plant
  unsigned rng = static_cast<unsigned>(
      std::fabs(root_x) * 73856093u +
      std::fabs(root_y) * 19349663u +
      std::fabs(root_z) * 83492791u + 0x9e3779b9u);
  auto rand01 = [&]() {
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return (rng & 0xFFFFu) / 65535.0f;
  };
  auto rand_signed = [&]() { return rand01() * 2.0f - 1.0f; };

  for (char c : current) {
    switch (c) {
      case 'F': {
        // Random bend before drawing this segment (organic sway)
        float bend = to_rad(4.0f + rand01() * 14.0f); // 4–18°
        yaw(t,   bend * rand_signed());
        pitch(t, bend * rand_signed() * 0.7f);
        roll(t,  bend * rand_signed() * 0.4f);

        float len_jit = 0.7f + rand01() * 0.55f;  // length scatter
        float rad_jit = 0.85f + rand01() * 0.3f;

        Segment s;
        s.ox = t.x; s.oy = t.y; s.oz = t.z;
        s.dx = t.hx; s.dy = t.hy; s.dz = t.hz;
        s.length = t.length * len_jit;
        s.radius0 = t.radius * rad_jit;
        s.radius1 = t.radius * params.radius_falloff * rad_jit;
        s.depth = t.depth;
        s.parent = t.parent;
        int my_idx = static_cast<int>(segs.size());
        segs.push_back(s);
        t.x += t.hx * s.length;
        t.y += t.hy * s.length;
        t.z += t.hz * s.length;
        t.length *= params.length_falloff * (0.9f + rand01() * 0.2f);
        t.radius *= params.radius_falloff;
        t.depth += 1;
        t.parent = my_idx;
        break;
      }
      case '+': yaw(t,  ang * (0.75f + rand01() * 0.5f)); break;
      case '-': yaw(t, -ang * (0.75f + rand01() * 0.5f)); break;
      case '&': pitch(t,  ang * (0.75f + rand01() * 0.5f)); break;
      case '^': pitch(t, -ang * (0.75f + rand01() * 0.5f)); break;
      case '\\': roll(t,  ang * (0.7f + rand01() * 0.6f)); break;
      case '/': roll(t, -ang * (0.7f + rand01() * 0.6f)); break;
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
                     float growth,
                     float shake_amp,
                     float shake_phase,
                     int sides) {
  destroy();
  if (segs.empty()) return;
  growth = std::clamp(growth, 0.0f, 1.0f);
  if (growth <= 0.001f) return;

  int max_depth = 0;
  for (const auto& s : segs)
    max_depth = std::max(max_depth, s.depth);
  const float depth_span = static_cast<float>(max_depth + 1);

  std::vector<float> len_scale(segs.size(), 0.0f);
  std::vector<float> ox(segs.size()), oy(segs.size()), oz(segs.size());

  for (size_t i = 0; i < segs.size(); ++i) {
    const Segment& s = segs[i];
    float start_g = s.depth / depth_span;
    float end_g   = (s.depth + 1) / depth_span;
    float local = 0.0f;
    if (growth <= start_g) local = 0.0f;
    else if (growth >= end_g) local = 1.0f;
    else {
      float t = (growth - start_g) / (end_g - start_g);
      local = t * t * (3.0f - 2.0f * t);
    }
    len_scale[i] = local;

    if (s.parent >= 0 && s.parent < static_cast<int>(segs.size())) {
      const Segment& p = segs[static_cast<size_t>(s.parent)];
      float ps = len_scale[static_cast<size_t>(s.parent)];
      ox[i] = ox[static_cast<size_t>(s.parent)] + p.dx * p.length * ps;
      oy[i] = oy[static_cast<size_t>(s.parent)] + p.dy * p.length * ps;
      oz[i] = oz[static_cast<size_t>(s.parent)] + p.dz * p.length * ps;
    } else {
      ox[i] = s.ox;
      oy[i] = s.oy;
      oz[i] = s.oz;
    }

    // Lateral shake — stronger higher up
    if (shake_amp > 1e-4f) {
      float w = shake_amp * (0.15f + s.depth * 0.35f);
      float ph = shake_phase + s.depth * 0.85f;
      ox[i] += std::sin(ph) * w;
      oz[i] += std::cos(ph * 1.3f) * w * 0.7f;
    }
  }

  struct Vertex {
    float x, y, z;
    float nx, ny, nz;
    float r, g, b;
  };

  std::vector<Vertex> verts;
  std::vector<unsigned> indices;

  auto add_cylinder = [&](const Segment& s, float origin_x, float origin_y, float origin_z,
                          float scale) {
    if (scale < 0.02f) return;
    float len = s.length * scale;
    float r0 = s.radius0 * scale;
    float r1 = s.radius1 * scale;
    float hx = s.dx, hy = s.dy, hz = s.dz;
    float rx, ry, rz;
    if (std::fabs(hy) < 0.9f) { rx = hz; ry = 0.0f; rz = -hx; }
    else { rx = 0.0f; ry = -hz; rz = hy; }
    float rlen = std::sqrt(rx*rx + ry*ry + rz*rz);
    if (rlen > 1e-8f) { rx /= rlen; ry /= rlen; rz /= rlen; }
    float ux = hy * rz - hz * ry;
    float uy = hz * rx - hx * rz;
    float uz = hx * ry - hy * rx;

    for (int i = 0; i < sides; ++i) {
      float a0 = (i / static_cast<float>(sides)) * 2.0f * kPi;
      float a1 = ((i + 1) / static_cast<float>(sides)) * 2.0f * kPi;
      float c0 = std::cos(a0), s0 = std::sin(a0);
      float c1 = std::cos(a1), s1 = std::sin(a1);

      float bx0 = origin_x + (rx * c0 + ux * s0) * r0;
      float by0 = origin_y + (ry * c0 + uy * s0) * r0;
      float bz0 = origin_z + (rz * c0 + uz * s0) * r0;
      float bx1 = origin_x + (rx * c1 + ux * s1) * r0;
      float by1 = origin_y + (ry * c1 + uy * s1) * r0;
      float bz1 = origin_z + (rz * c1 + uz * s1) * r0;

      float tip_x = origin_x + hx * len;
      float tip_y = origin_y + hy * len;
      float tip_z = origin_z + hz * len;
      float tx0 = tip_x + (rx * c0 + ux * s0) * r1;
      float ty0 = tip_y + (ry * c0 + uy * s0) * r1;
      float tz0 = tip_z + (rz * c0 + uz * s0) * r1;
      float tx1 = tip_x + (rx * c1 + ux * s1) * r1;
      float ty1 = tip_y + (ry * c1 + uy * s1) * r1;
      float tz1 = tip_z + (rz * c1 + uz * s1) * r1;

      float nx0 = rx * c0 + ux * s0, ny0 = ry * c0 + uy * s0, nz0 = rz * c0 + uz * s0;
      float nx1 = rx * c1 + ux * s1, ny1 = ry * c1 + uy * s1, nz1 = rz * c1 + uz * s1;

      float shade = 1.0f - s.depth * 0.06f;
      if (shade < 0.4f) shade = 0.4f;
      float r = cr * shade, g = cg * shade, b = cb * shade;

      unsigned v = static_cast<unsigned>(verts.size());
      verts.push_back({bx0, by0, bz0, nx0, ny0, nz0, r, g, b});
      verts.push_back({bx1, by1, bz1, nx1, ny1, nz1, r, g, b});
      verts.push_back({tx1, ty1, tz1, nx1, ny1, nz1, r, g, b});
      verts.push_back({tx0, ty0, tz0, nx0, ny0, nz0, r, g, b});
      indices.push_back(v+0); indices.push_back(v+1); indices.push_back(v+2);
      indices.push_back(v+0); indices.push_back(v+2); indices.push_back(v+3);
    }
  };

  for (size_t i = 0; i < segs.size(); ++i)
    add_cylinder(segs[i], ox[i], oy[i], oz[i], len_scale[i]);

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

void GrowingTree::trigger_shake(float strength) {
  shake_amp = std::max(shake_amp, strength);
}

void GrowingTree::update(float dt) {
  bool need_rebuild = false;

  if (!finished) {
    growth += grow_speed * dt;
    if (growth >= 1.0f) {
      growth = 1.0f;
      finished = true;
      need_rebuild = true;
    }
    int bucket = static_cast<int>(growth * 48.0f);
    if (bucket != last_built_bucket) {
      last_built_bucket = bucket;
      need_rebuild = true;
    }
  }

  if (shake_amp > 0.001f) {
    shake_phase += dt * 14.0f;
    shake_amp *= std::exp(-dt * 2.2f); // decay
    if (shake_amp < 0.01f) shake_amp = 0.0f;
    int sb = static_cast<int>(shake_phase * 8.0f);
    if (sb != last_shake_bucket || shake_amp == 0.0f) {
      last_shake_bucket = sb;
      need_rebuild = true;
    }
  }

  if (need_rebuild)
    rebuild_mesh();
}

void GrowingTree::rebuild_mesh() {
  mesh.build(segments, r, g, b, growth, shake_amp, shake_phase, 6);
}

} // namespace axioth
