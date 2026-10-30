// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

#include <string>
#include <vector>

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
  // Production for 'F' only for now; other symbols pass through.
  // Include + - & ^ \ / [ ] for full 3D branching.
  std::string rule_F = "F[+F]F[-F]F";
  int   iterations = 3;
  float angle_deg  = 25.0f;
  float length     = 1.2f;
  float length_falloff = 0.75f;
  float radius     = 0.18f;
  float radius_falloff = 0.65f;
  // Optional secondary rule for variation
  std::string rule_X; // if non-empty, X is rewritten too; axiom may use X
};

// Preset “species” for visual variety
enum class TreeSpecies {
  Classic,      // planar-ish F[+F]F[-F]F
  Bushy,        // more branches, wider angle
  TallSpire,    // fewer side branches, steeper
  Twisted,      // uses roll in the rule
  Fern,         // asymmetric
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

  void build(const std::vector<Segment>& segs,
             float r, float g, float b,
             int sides = 6);
  void destroy();
  void draw() const;
};

} // namespace axioth
