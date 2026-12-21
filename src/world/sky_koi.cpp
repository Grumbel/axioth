// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ingo Ruhnke <grumbel@gmail.com>
#include "world/sky_koi.hpp"

#include "render/camera.hpp"
#include "render/environment.hpp"
#include "world/heightmap.hpp"
#include "world/ray_heightmap.hpp"

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cmath>

namespace axioth {
namespace {

using glm::vec3;
constexpr float visit_duration = 16.0f;
constexpr int max_visits = 4;
constexpr vec3 up{0,1,0};

// Include outer lanes and the sweep of the tails. A triangle cannot
// be higher than its highest corner, including across world seams.
float highest_corner(const Heightmap& map, vec3 center, float extent) {
  int x0 = std::floor((center.x - extent)/map.cell_size);
  int x1 = std::ceil((center.x + extent)/map.cell_size);
  int z0 = std::floor((center.z - extent)/map.cell_size);
  int z1 = std::ceil((center.z + extent)/map.cell_size);
  float highest = 0;
  for (int z = z0; z <= z1; ++z)
    for (int x = x0; x <= x1; ++x)
      highest = std::max(highest, map.corner_height(x, z));
  return highest;
}

} // namespace

SkyKoi::SkyKoi(const Heightmap& map) : m_fish(make_koi()) {
  float size = map.size_x*map.cell_size;
  // The large school crosses the central canyon. The outer schools
  // follow smaller loops above the different plateaus.
  m_schools = {
    {{size*0.50f, 42, size*0.5f-51}, 66,  6.4f, 2.40f, 1.23f, 0, false},
    {{size*0.29f, 45, size*0.30f}, 54, -9.0f, 2.25f, 2.16f, 1, false},
    {{size*0.74f, 47, size*0.39f}, 67, 11.0f, 2.60f, 5.35f, 2, false},
    {{size*0.65f, 46, size*0.76f}, 81, -8.0f, 2.15f, 1.65f, 1, false},
    {{size*0.26f, 61, size*0.70f}, 64, 10.0f, 3.15f, 2.85f, 0, false}
  };
  // Give the larger world more schools, including a flight across a seam.
  for (int i = 0; i < 10; ++i) {
    float x = ((i*7)%11)/11.0f, z = ((i*5+2)%13)/13.0f;
    m_schools.push_back({{x*size, 51, z*size}, 68, 9.0f, 2.4f, i*1.1f, i%3, false});
  }
  for (auto& s : m_schools) {
    float floor = highest_corner(map, s.center, s.radius+8*s.scale);
    s.center.y = std::max(s.center.y, floor+6*s.scale);
  }
}

SkyKoi::~SkyKoi() {
  for (auto& fish : m_fish) fish.destroy();
}

void SkyKoi::call(const Camera& c, const Heightmap& map) {
  // Keep the entire loop clear of nearby ridges when aiming into a canyon.
  auto hit = raycast_heightmap(map, c.pos_x,c.pos_y,c.pos_z, c.fwd_x,c.fwd_y,c.fwd_z, 24.0f);
  vec3 center = vec3(c.pos_x,c.pos_y,c.pos_z) +
                vec3(c.fwd_x,c.fwd_y,c.fwd_z) * (hit.hit ? hit.t : 24.0f);
  constexpr float radius = 8.0f;
  float floor = highest_corner(map, center, radius+8.0f);
  center.y = std::max(center.y, floor + 6.0f);

  auto visitor = [](const School& s) { return s.visiting; };
  if (std::count_if(m_schools.begin(), m_schools.end(), visitor) >= max_visits)
    m_schools.erase(std::find_if(m_schools.begin(), m_schools.end(), visitor));

  float angle = std::atan2(-c.fwd_z, -c.fwd_x);
  m_schools.push_back({center, radius, 5.6f, 1.16f, angle, m_next_palette, true});
  m_next_palette = (m_next_palette + 1) % m_fish.size();
}

void SkyKoi::update(float dt) {
  for (auto& s : m_schools) s.age += dt;
  std::erase_if(m_schools, [](const School& s) {
    return s.visiting && s.age >= visit_duration;
  });
}

void SkyKoi::draw(Environment& environment) const {
  for (const School& s : m_schools) {
    if (!environment.place(s.center.x,s.center.z,s.radius + 8*s.scale)) continue;
    // Radial and vertical offsets keep the followers in a loose V.
    for (int i = 0; i < 5; ++i) {
      float lane = (i % 2 == 0 ? -1 : 1) * ((i+1)/2);
      float radius = s.radius + lane*s.scale*1.65f;
      float time = s.age - std::abs(lane)*s.scale*5.2f/std::abs(s.speed);
      float scale = s.scale * (i == 0 ? 1.0f : 0.67f - i*0.06f);
      if (s.visiting) {
        scale *= glm::smoothstep(0.0f, 0.65f, time)
               * glm::smoothstep(0.0f, 2.0f, visit_duration-s.age);
        if (scale < 0.001f) continue;
      }

      float omega = s.speed/s.radius;
      float angle = s.angle + time*omega;
      vec3 radial{std::cos(angle), 0, std::sin(angle)};
      vec3 tangent{-radial.z, 0, radial.x};
      float bob = 0.56f*time + 1.4f*i;
      float height = s.scale * (0.82f*std::sin(bob) + 1.39f*lane);
      vec3 pos = s.center + radius*radial + height*up;
      vec3 velocity = radius*omega*tangent + 0.82f*s.scale*0.56f*std::cos(bob)*up;
      vec3 forward = glm::normalize(velocity);
      vec3 side = glm::normalize(glm::cross(forward, up));
      vec3 vertical = glm::cross(side, forward);
      float roll = 0.24f*std::sin(bob + 0.8f);
      vec3 bank = std::cos(roll)*vertical + std::sin(roll)*side;
      glm::mat4 pose{glm::vec4(scale*forward, 0), glm::vec4(scale*bank, 0),
                     glm::vec4(scale*glm::cross(forward, bank), 0), glm::vec4(pos, 1)};
      float phase = time*(2.9f + 0.17f*i) + i;
      environment.koi_pose(glm::value_ptr(pose), phase);
      m_fish[(s.palette + i) % m_fish.size()].draw();
    }
  }
}

} // namespace axioth
