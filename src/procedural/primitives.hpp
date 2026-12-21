// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

#include <vector>

namespace axioth {

struct Heightmap;

// Accumulator for flat-shaded coloured boxes / simple shapes → one GPU mesh.
struct MeshBuilder {
  struct V {
    float x, y, z;
    float nx, ny, nz;
    float r, g, b;
  };
  std::vector<V> verts;
  std::vector<unsigned> indices;

  void clear() { verts.clear(); indices.clear(); }

  void add_box(float cx, float cy, float cz,
               float hx, float hy, float hz,
               float r, float g, float b);

  // Yaw around world up (degrees), then place box
  void add_box_yaw(float cx, float cy, float cz,
                   float hx, float hy, float hz,
                   float yaw_deg,
                   float r, float g, float b);

  void add_wedge(float cx, float cy, float cz,
                 float hx, float hy, float hz,
                 float yaw_deg,
                 float r, float g, float b);
};

struct PrimMesh {
  unsigned vao = 0;
  unsigned vbo = 0;
  unsigned ebo = 0;
  int index_count = 0;
  float center_x = 0, center_z = 0, radius = 0;

  void destroy();
  void draw() const;
  static PrimMesh from_builder(const MeshBuilder& b);

  static PrimMesh box(float cx, float cy, float cz,
                      float hx, float hy, float hz,
                      float r, float g, float b);
  static PrimMesh robot(float x, float base_y, float z,
                        float scale = 1.0f,
                        float r = 0.7f, float g = 0.7f, float b = 0.75f);

  // Tron-style light tank: flat body, block turret, side “treads”
  static PrimMesh tank(float x, float base_y, float z,
                       float yaw_deg = 0.0f,
                       float scale = 1.0f);

  // Arched tunnel segment along +X of given length
  static PrimMesh tunnel_segment(float x, float y, float z,
                                 float length, float radius,
                                 float yaw_deg = 0.0f);

  // Tall beacon / radio tower
  static PrimMesh beacon_tower(float x, float base_y, float z, float height);

  // Floating geometric crystal (stacked boxes / wedges)
  static PrimMesh crystal(float x, float y, float z, float scale);

  // Open circular portal facing along local +X
  static PrimMesh portal_ring(float x, float y, float z, float radius, float yaw_deg = 0.0f);
};

// Lightweight animated tank that rebuilds its mesh when pose changes.
struct MovingTank {
  float x = 0, y = 0, z = 0;
  float yaw_deg = 0;
  float scale = 1.5f;
  float speed = 8.0f;       // world units / sec along path
  float path_t = 0;         // 0..1 along patrol loop
  // Rectangular patrol in XZ (centre + half extents)
  float cx = 0, cz = 0;
  float hx = 40.0f, hz = 25.0f;
  PrimMesh mesh;
  bool dirty = true;

  void set_pose(float px, float py, float pz, float yaw);
  void update(float dt, const Heightmap* map /*nullable*/);
  void draw() const { mesh.draw(); }
  void destroy() { mesh.destroy(); }
};

} // namespace axioth
