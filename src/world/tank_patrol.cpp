// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ingo Ruhnke <grumbel@gmail.com>
#include "world/tank_patrol.hpp"
#include "world/heightmap.hpp"
#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <cmath>

namespace axioth {

glm::mat4 TankPatrol::pose(const Heightmap& map) const {
  glm::vec2 radial{std::cos(angle),std::sin(angle)};
  glm::vec2 p = center + radius*radial;
  glm::vec2 along = radius == 0 ? radial :
      glm::vec2{-radial.y,radial.x} * std::copysign(1.0f,speed);
  glm::vec2 across{-along.y,along.x};

  // Fit a plane to four contact patches instead of snapping to a new
  // face normal at each tile edge. Keep the belly clear on convex crests.
  float length = 1.4f*scale, width = 0.96f*scale;
  auto sample = [&](float x, float z) {
    auto q = p + x*along + z*across;
    return map.height_at_world(q.x,q.y);
  };
  float a = sample(length,width), b = sample(length,-width);
  float c = sample(-length,width), d = sample(-length,-width);
  float pitch = (a+b-c-d)/(4*length);
  float bank = (a+c-b-d)/(4*width);
  float y = std::max((a+b+c+d)*0.25f, sample(0,0)-0.12f*scale);
  glm::vec3 forward = glm::normalize(glm::vec3{along.x,pitch,along.y});
  glm::vec3 up = glm::normalize(glm::cross(glm::vec3{across.x,bank,across.y},forward));
  return {glm::vec4(scale*forward,0), glm::vec4(scale*up,0),
          glm::vec4(scale*glm::cross(forward,up),0), glm::vec4(p.x,y,p.y,1)};
}

bool TankPatrol::passable(const Heightmap& map) const {
  TankPatrol sample = *this;
  int count = radius == 0 ? 1 : static_cast<int>(std::ceil(glm::two_pi<float>()*radius/4));
  for (int i = 0; i < count; ++i) {
    sample.angle = angle + glm::two_pi<float>()*i/count;
    auto model = sample.pose(map);
    if (model[1].y < 0.85f*scale || model[3].y < 4.0f) return false;
  }
  return true;
}

void TankPatrol::advance(float dt) {
  if (radius == 0) return;
  angle = std::fmod(angle + dt*speed/radius, glm::two_pi<float>());
  travel += dt*std::abs(speed)/scale;
}

} // namespace axioth
