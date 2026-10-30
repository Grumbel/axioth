// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

// Simple geometric-primitive meshes for 80s CGI robots / tanks.

namespace axioth {

struct PrimMesh {
  unsigned vao = 0;
  unsigned vbo = 0;
  unsigned ebo = 0;
  int index_count = 0;

  void destroy();
  void draw() const;

  // Axis-aligned box centred at (cx,cy,cz) with half-extents (hx,hy,hz)
  static PrimMesh box(float cx, float cy, float cz,
                      float hx, float hy, float hz,
                      float r, float g, float b);

  // Classic blocky robot standing on y=base at (x,z)
  static PrimMesh robot(float x, float base_y, float z,
                        float scale = 1.0f,
                        float r = 0.7f, float g = 0.7f, float b = 0.75f);
};

} // namespace axioth
