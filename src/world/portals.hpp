// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

#include <glm/vec3.hpp>

namespace axioth {

struct Camera;

struct Portal {
  glm::vec3 center;
  glm::vec3 normal; // Horizontal unit vector along the passage.
  float yaw() const;
};

inline constexpr float portal_radius = 3.65f;
inline constexpr Portal lookout{{245.5f, 32, 270}, {0,0,-1}};
inline constexpr Portal viaduct{{20, 27.5f, 179}, {1,0,0}};

// Test the whole movement segment, including frames that skip the plane.
void traverse_portals(glm::vec3 previous, Camera& camera);

} // namespace axioth
