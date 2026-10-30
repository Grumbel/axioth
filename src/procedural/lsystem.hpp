// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

#include <string>
#include <vector>
#include <cmath>

namespace axioth {

// One branch segment produced by the turtle.
struct Segment {
  float ox, oy, oz;       // origin
  float dx, dy, dz;       // unit direction
  float length;
  float radius0;          // at base
  float radius1;          // at tip
  int   depth;
  int   parent;           // index in segments, -1 = root
};

struct LSystemParams {
  std::string axiom = "F";
  // Simple deterministic rules for a classic 3D tree
  // F → F[+F]F[-F]F   (with pitch/roll variants)
  // We hard-code a few nice defaults; later these become editable strings.
  int   iterations = 3;
  float angle_deg  = 25.0f;
  float length     = 1.2f;
  float length_falloff = 0.75f;
  float radius     = 0.18f;
  float radius_falloff = 0.65f;
  float tropism    = 0.0f; // optional upward bias later
};

// Derive a segment list from a classic 3D turtle interpretation.
std::vector<Segment> derive_tree(const LSystemParams& params,
                                 float root_x, float root_y, float root_z);

// Build a simple faceted-cylinder mesh from segments (pos + normal + color).
struct TreeMesh {
  unsigned vao = 0;
  unsigned vbo = 0;
  unsigned ebo = 0;
  int index_count = 0;

  void build(const std::vector<Segment>& segs,
             float r, float g, float b,
             int sides = 6);
  void destroy();
  void draw() const;
};

} // namespace axioth
