// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ingo Ruhnke <grumbel@gmail.com>
#include "render/camera.hpp"
#include "world/portals.hpp"

#include <glm/glm.hpp>
#include <cmath>
#include <stdexcept>

int main() {
  using namespace axioth;
  using glm::vec3;
  Camera camera;
  camera.yaw = -90;
  camera.pitch = -15;
  auto move = [&](vec3 from, vec3 to) {
    camera.pos_x = to.x;
    camera.pos_y = to.y;
    camera.pos_z = to.z;
    traverse_portals(from, camera);
    return vec3{camera.pos_x, camera.pos_y, camera.pos_z};
  };

  // Cross off-center and continue moving past the destination plane.
  vec3 start = lookout.center + vec3{1,2,3};
  vec3 end = move(start, lookout.center + vec3{1,2,-4});
  if (glm::distance(end, viaduct.center + vec3{4,2,1}) > 0.0001f ||
      std::abs(camera.yaw) > 0.0001f || camera.pitch != -15 || camera.fwd_x < 0.96f)
    throw std::runtime_error("Portal lost offset, remaining motion or view direction");

  vec3 back = move(end, viaduct.center + vec3{-3,2,1});
  if (glm::distance(back, start) > 0.0001f || std::abs(camera.yaw + 90) > 0.0001f)
    throw std::runtime_error("Reverse crossing did not restore original pose");

  // Test at the intersection, even if the endpoint is inside the radius.
  vec3 miss = lookout.center + vec3{0,0,-3};
  if (move(lookout.center + vec3{9,0,1}, miss) != miss)
    throw std::runtime_error("Passing outside the aperture triggered the portal");

  vec3 exact = move(miss, lookout.center);
  if (exact.x >= viaduct.center.x || glm::distance(exact, viaduct.center) > 0.002f ||
      move(exact, exact) != exact)
    throw std::runtime_error("Exact landing failed to clear the exit plane");
}
