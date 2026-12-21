// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ingo Ruhnke <grumbel@gmail.com>
#include "world/tanks.hpp"

#include "render/environment.hpp"
#include "render/camera.hpp"
#include "world/layout.hpp"
#include "world/heightmap.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <cmath>
#include <iostream>
#include <random>

namespace axioth {

Tanks::Tanks(const Heightmap& map) : m_models{make_tank(false), make_tank(true)} {
  float size = map.size_x * map.cell_size;
  TankPatrol lookout{{size/2-8,size/2+62},32,-1.48f,-5.0f,2.3f};
  if (lookout.passable(map)) m_tanks.push_back(lookout);

  // Sample candidate loops within each sector. Reject cliff faces and
  // low channels where the canyon tunnels are laid out.
  std::mt19937 rng(2026);
  std::uniform_real_distribution<float> jitter(-0.41f,0.41f);
  constexpr int sectors = 6;
  for (int z = 0; z < sectors; ++z) {
    for (int x = 0; x < sectors; ++x) {
      for (int attempt = 0; attempt < 36; ++attempt) {
        glm::vec2 p{x+0.5f+jitter(rng),z+0.5f+jitter(rng)};
        p *= size/sectors;
        if (glm::distance(p,lookout.center) < 110) continue;
        TankPatrol tank{p, 46.0f-0.7f*attempt, 6*jitter(rng),
                        (x+z)%2 ? 9.0f : -11.0f, 1.9f+0.5f*jitter(rng)};
        if (tank.passable(map)) {
          m_tanks.push_back(tank);
          break;
        }
      }
    }
  }
  std::cout << "Tank patrols: " << m_tanks.size() << "\n";
}

Tanks::~Tanks() {
  for (auto& model : m_models) {
    model.chassis.destroy();
    model.turret.destroy();
  }
}

void Tanks::park(const Heightmap& map, float x, float z, float yaw, float scale) {
  TankPatrol tank{{x,z},0,glm::radians(yaw),0,scale};
  if (tank.passable(map)) m_tanks.push_back(tank);
}

void Tanks::update(float dt) {
  m_time += dt;
  for (auto& tank : m_tanks) tank.advance(dt);
}

void Tanks::prepare(const Heightmap& map, const Camera& camera, Environment& environment) {
  // Project nearby hull footprints onto the terrain using the same poses
  // as the models. Use the nearest image on either side of a world seam.
  m_poses.resize(m_tanks.size());
  std::array<glm::mat4,8> shadows;
  int count = 0;
  for (size_t i = 0; i < m_tanks.size(); ++i) {
    auto pose = m_tanks[i].pose(map);
    m_poses[i] = pose;
    float dx = shortest_delta(pose[3].x-camera.pos_x, layout::extent);
    float dz = shortest_delta(pose[3].z-camera.pos_z, layout::extent);
    if (dx*dx + dz*dz < 110*110 && count < static_cast<int>(shadows.size())) {
      pose[3].x = camera.pos_x + dx;
      pose[3].z = camera.pos_z + dz;
      shadows[count++] = glm::inverse(pose);
    }
  }
  environment.tank_shadows(glm::value_ptr(shadows.front()), count);
}

void Tanks::draw(Environment& environment) const {
  environment.material(Environment::Material::Tank);
  for (size_t i = 0; i < m_tanks.size(); ++i) {
    const auto& tank = m_tanks[i];
    if (!environment.place(tank.center.x,tank.center.y,tank.radius+4*tank.scale)) continue;
    const auto& model = m_models[i % m_models.size()];
    const auto& pose = m_poses[i];
    environment.pose(glm::value_ptr(pose), tank.travel);
    model.chassis.draw();

    float sweep = 0.66f * std::sin(m_time*0.68f + 2.4f*i);
    auto turret = glm::rotate(pose, sweep, glm::vec3{0,1,0});
    environment.pose(glm::value_ptr(turret), tank.travel);
    model.turret.draw();
  }
}

} // namespace axioth
