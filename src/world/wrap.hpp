// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

#include <cmath>

namespace axioth {

inline int wrap(int index, int count) {
  int r = index % count;
  return r < 0 ? r + count : r;
}

inline float wrap(float x, float period) {
  float r = x - period * std::floor(x / period);
  return r < period ? r : 0.0f; // A tiny negative input can round up to period.
}

// Signed displacement to the nearest periodic image.
inline float shortest_delta(float delta, float period) {
  return delta - period * std::round(delta / period);
}

} // namespace axioth
