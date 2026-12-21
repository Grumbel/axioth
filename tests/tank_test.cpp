// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ingo Ruhnke <grumbel@gmail.com>
#include "world/tank_patrol.hpp"
#include "world/heightmap.hpp"
#include <glm/gtc/constants.hpp>
#include <cmath>
#include <stdexcept>

int main() {
  using namespace axioth;
  Heightmap map{16,16,8,1,std::vector<int>(16*16,10)};
  // Follow one lap across both seams. Negative speed reverses the hull
  // as well as the direction of travel.
  for (float speed : {-8.0f,8.0f}) {
    TankPatrol tank{{0,0},24,0,speed,2};
    auto start = tank.pose(map);
    float dt = glm::two_pi<float>()*tank.radius/std::abs(speed)/120;
    for (int i = 0; i < 120; ++i) {
      auto pose = tank.pose(map);
      tank.advance(dt);
      auto next = tank.pose(map);
      if (glm::dot(next[3]-pose[3], pose[0]) <= 0 ||
          std::abs(next[3].y-10) > 0.0001f || next[1].y < 1.99f)
        throw std::runtime_error("Patrol lost heading or ground contact");
    }
    if (glm::distance(tank.pose(map)[3],start[3]) > 0.001f)
      throw std::runtime_error("Patrol did not close");
  }

  for (int z = 0; z < map.size_z; ++z)
    for (int x = 0; x < map.size_x; ++x)
      map.heights[z*map.size_x+x] = 2*x + z;
  TankPatrol parked{{64,64},0,0,0,2};
  auto pose = parked.pose(map);
  for (float x : {-1.4f,1.4f}) {
    for (float z : {-0.96f,0.96f}) {
      auto p = pose*glm::vec4{x,0,z,1};
      if (std::abs(p.y-map.height_at_world(p.x,p.z)) > 0.001f)
        throw std::runtime_error("Tank does not match sloping plane");
    }
  }
  if (!parked.passable(map)) throw std::runtime_error("Gentle slope rejected");
  parked.center.x = 0;
  if (parked.passable(map)) throw std::runtime_error("Cliff accepted");
}
