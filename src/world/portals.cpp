// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ingo Ruhnke <grumbel@gmail.com>
#include "world/portals.hpp"
#include "render/camera.hpp"

#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>

namespace axioth {

float Portal::yaw() const {
  return glm::degrees(std::atan2(normal.z, normal.x));
}

namespace {

using glm::vec3;

bool cross(const Portal& in, const Portal& out, vec3 previous, Camera& camera) {
  vec3 end{camera.pos_x, camera.pos_y, camera.pos_z};
  vec3 normal = in.normal;
  float before = glm::dot(previous-in.center, normal);
  float after = glm::dot(end-in.center, normal);
  if (!((before < 0 && after >= 0) || (before > 0 && after <= 0))) return false;

  vec3 hit = glm::mix(previous, end, before/(before-after)) - in.center;
  if (glm::dot(hit, hit) > portal_radius*portal_radius) return false;

  // Preserve the lateral offset and movement left over after crossing.
  // Leave the camera just clear of the exit plane even on an exact hit.
  vec3 up{0,1,0};
  float lateral = glm::dot(end-in.center, glm::cross(normal, up));
  vec3 exit = out.center + lateral*glm::cross(out.normal, up)
            + (end.y-in.center.y)*up
            + std::copysign(std::max(std::abs(after), 0.001f), -before)*out.normal;
  camera.pos_x = exit.x;
  camera.pos_y = exit.y;
  camera.pos_z = exit.z;
  camera.yaw += out.yaw()-in.yaw();
  camera.update_vectors();
  return true;
}

} // namespace

void traverse_portals(vec3 previous, Camera& camera) {
  if (!cross(lookout, viaduct, previous, camera))
    cross(viaduct, lookout, previous, camera);
}

} // namespace axioth
