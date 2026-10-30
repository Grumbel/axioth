// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

#include <string>
#include <vector>
#include <cmath>

namespace axioth {

struct Segment {
  float ox, oy, oz;
  float dx, dy, dz;
  float length;
  float radius0;
  float radius1;
  int   depth;
  int   parent;
};

struct LSystemParams {
  std::string axiom = "F";
  std::string rule_F = "F[+F]F[-F]F";
  int   iterations = 3;
  float angle_deg  = 25.0f;
  float length     = 1.2f;
  float length_falloff = 0.75f;
  float radius     = 0.18f;
  float radius_falloff = 0.65f;
  std::string rule_X;
};

enum class TreeSpecies {
  Classic,
  Bushy,
  TallSpire,
  Twisted,
  Fern,
  Count
};

LSystemParams params_for_species(TreeSpecies s, unsigned variation_seed = 0);

std::vector<Segment> derive_tree(const LSystemParams& params,
                                 float root_x, float root_y, float root_z);

struct TreeMesh {
  unsigned vao = 0;
  unsigned vbo = 0;
  unsigned ebo = 0;
  int index_count = 0;

  // shake_amp / shake_phase: lateral sway, stronger on higher branches
  void build(const std::vector<Segment>& segs,
             float r, float g, float b,
             float growth = 1.0f,
             float shake_amp = 0.0f,
             float shake_phase = 0.0f,
             int sides = 6);
  void destroy();
  void draw() const;
};

struct GrowingTree {
  std::vector<Segment> segments;
  TreeMesh mesh;
  float root_x = 0, root_y = 0, root_z = 0;
  float growth = 0.0f;
  float grow_speed = 0.35f;
  float r = 0.3f, g = 0.5f, b = 0.4f;
  bool finished = false;
  int last_built_bucket = -1;

  float shake_amp = 0.0f;
  float shake_phase = 0.0f;
  int last_shake_bucket = -1;

  void trigger_shake(float strength = 1.0f);
  void update(float dt);
  void rebuild_mesh();
  void draw() const { mesh.draw(); }

  // Rough radius for picking
  float pick_radius() const { return 2.5f; }
  float dist2_to(float x, float y, float z) const {
    float dx = x - root_x, dy = y - root_y, dz = z - root_z;
    return dx*dx + dy*dy + dz*dz;
  }
};

} // namespace axioth
