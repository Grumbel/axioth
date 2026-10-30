// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

#include <vector>

namespace axioth {

struct Metaball {
  float x = 0, y = 0, z = 0;
  float radius = 1.0f;
};

struct MetaballField {
  std::vector<Metaball> balls;
  float threshold = 1.0f;

  float sample(float px, float py, float pz) const;

  // Gradient via central differences (for normals).
  void gradient(float px, float py, float pz,
                float& gx, float& gy, float& gz) const;
};

// GPU mesh for a metaball isosurface (marching cubes).
struct MetaballMesh {
  unsigned vao = 0;
  unsigned vbo = 0;
  unsigned ebo = 0;
  int index_count = 0;

  // resolution: cells along the longest bound axis (16–48 is typical).
  void build(const MetaballField& field,
             float min_x, float min_y, float min_z,
             float max_x, float max_y, float max_z,
             int resolution,
             float r, float g, float b);
  void destroy();
  void draw() const;
};

} // namespace axioth
