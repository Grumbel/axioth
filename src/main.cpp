// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
//
// Place trees with E / F / LMB / gamepad X – they wave-grow from the ground.

#include "app/window.hpp"
#include "render/camera.hpp"
#include "render/gl_loader.hpp"
#include "render/shader.hpp"
#include "world/heightmap.hpp"
#include "world/biome_grid.hpp"
#include "world/ray_heightmap.hpp"
#include "procedural/lsystem.hpp"
#include "procedural/primitives.hpp"
#include "procedural/metaballs.hpp"

#include <SDL3/SDL.h>
#include <iostream>
#include <chrono>
#include <vector>
#include <cmath>

static const char* kVertSrc = R"(
#version 330 core
layout(location = 0) in vec3 a_pos;
layout(location = 1) in vec3 a_normal;
layout(location = 2) in vec3 a_color;
uniform mat4 u_mvp;
out vec3 v_color;
out vec3 v_normal;
out vec3 v_world_pos;
void main() {
  v_color = a_color;
  v_normal = a_normal;
  v_world_pos = a_pos;
  gl_Position = u_mvp * vec4(a_pos, 1.0);
}
)";

static const char* kFragSrc = R"(
#version 330 core
in vec3 v_color;
in vec3 v_normal;
in vec3 v_world_pos;
uniform vec3 u_light_dir;
uniform vec3 u_ambient;
uniform vec3 u_light_color;
uniform vec3 u_point_pos;
uniform vec3 u_point_color;
// range fixed in shader
out vec4 frag_color;
void main() {
  vec3 n = normalize(v_normal);
  float ndotl = max(dot(n, normalize(-u_light_dir)), 0.0);
  float wrap = ndotl * 0.55 + 0.25;
  vec3 lit = v_color * (u_ambient + u_light_color * wrap);

  // Player point light
  vec3 to_p = u_point_pos - v_world_pos;
  float dist = length(to_p);
  vec3 ldir = to_p / max(dist, 1e-4);
  float atten = clamp(1.0 - dist / 55.0, 0.0, 1.0);
  atten = atten * atten;
  float pnd = max(dot(n, ldir), 0.0);
  lit += v_color * u_point_color * pnd * atten * 1.4;

  frag_color = vec4(lit, 1.0);
}
)";

int main(int argc, char* argv[]) {
  (void)argc;
  (void)argv;

  try {
    axioth::Window window("Axioth – plant trees (E / LMB)", 1280, 720);

    if (!axioth::gl::load()) {
      throw std::runtime_error("Failed to load required OpenGL functions");
    }

    if (axioth::gl::GetString) {
      std::cout << "GL_VENDOR   : " << axioth::gl::GetString(GL_VENDOR)   << "\n"
                << "GL_RENDERER : " << axioth::gl::GetString(GL_RENDERER) << "\n"
                << "GL_VERSION  : " << axioth::gl::GetString(GL_VERSION)  << "\n";
    }

    axioth::gl::Enable(GL_DEPTH_TEST);

    axioth::Shader shader;
    if (!shader.load(kVertSrc, kFragSrc)) {
      throw std::runtime_error("Failed to compile shader");
    }

    axioth::Heightmap map = axioth::Heightmap::generate_sentinel_like(64, 2026);
    axioth::BiomeGrid biomes;
    biomes.resize(map.size_x, map.size_z);
    biomes.fill_branching_maze(2026u, 0);
    biomes.fill_sierpinski_mask(3);

    axioth::HeightmapMesh land_mesh;
    land_mesh.build(map, &biomes);

    static const axioth::TreeSpecies species_cycle[] = {
      axioth::TreeSpecies::Classic,
      axioth::TreeSpecies::Bushy,
      axioth::TreeSpecies::TallSpire,
      axioth::TreeSpecies::Twisted,
      axioth::TreeSpecies::Fern,
    };
    static const float species_colors[][3] = {
      {0.28f, 0.55f, 0.42f},
      {0.40f, 0.35f, 0.55f},
      {0.50f, 0.42f, 0.22f},
      {0.22f, 0.48f, 0.50f},
      {0.30f, 0.52f, 0.28f},
    };

    std::vector<axioth::GrowingTree> trees;
    int plant_count = 0;

    auto plant_at = [&](float wx, float wy, float wz) {
      int si = plant_count % 5;
      auto species = species_cycle[si];
      auto p = axioth::params_for_species(
          species, static_cast<unsigned>(plant_count * 97 + 13));
      axioth::GrowingTree gt;
      gt.segments = axioth::derive_tree(p, wx, wy, wz);
      gt.root_x = wx; gt.root_y = wy; gt.root_z = wz;
      gt.r = species_colors[si][0];
      gt.g = species_colors[si][1];
      gt.b = species_colors[si][2];
      gt.growth = 0.0f;
      // Slower growth; larger/more complex trees take longer
      float complexity = static_cast<float>(p.iterations) * p.length;
      gt.grow_speed = 0.08f + 0.14f / (0.8f + complexity * 0.35f); // ~0.08–0.18
      // Extra jitter so two plants never feel the same pace
      gt.grow_speed *= 0.75f + 0.5f * (static_cast<float>((plant_count * 17) % 10) / 9.0f);
      gt.finished = false;
      gt.last_built_bucket = -1;
      gt.rebuild_mesh();
      trees.push_back(std::move(gt));
      ++plant_count;
      std::cout << "Planted tree #" << plant_count
                << " at (" << wx << ", " << wy << ", " << wz << ")\n";
    };

    // A few starter trees already grown
    {
      int planted = 0;
      for (int z = 6; z < map.size_z - 6 && planted < 5; z += 8) {
        for (int x = 6; x < map.size_x - 6 && planted < 5; x += 8) {
          if (map.height_at(x, z) < 2) continue;
          float wx = (x + 0.5f) * map.cell_size;
          float wy = map.world_height_at(x, z);
          float wz = (z + 0.5f) * map.cell_size;
          plant_at(wx, wy, wz);
          trees.back().growth = 1.0f;
          trees.back().finished = true;
          trees.back().rebuild_mesh();
          ++planted;
        }
      }
    }

    // World props: robots, Tron tanks, tunnels, towers, crystals, portals
    std::vector<axioth::PrimMesh> props;
    {
      int n_robot = 0, n_tank = 0, n_tower = 0, n_crystal = 0;
      for (int z = 4; z < map.size_z - 4; z += 6) {
        for (int x = 4; x < map.size_x - 4; x += 6) {
          int h = map.height_at(x, z);
          float wx = (x + 0.5f) * map.cell_size;
          float wy = map.world_height_at(x, z);
          float wz = (z + 0.5f) * map.cell_size;
          int key = (x * 13 + z * 7) % 11;

          if (key == 0 && h >= 1 && n_robot < 6) {
            float sc = 0.85f + (n_robot % 3) * 0.3f;
            props.push_back(axioth::PrimMesh::robot(wx, wy, wz, sc,
                0.6f + 0.05f*n_robot, 0.65f, 0.7f));
            ++n_robot;
          } else if (key == 1 && h >= 2 && n_tank < 5) {
            float yaw = static_cast<float>((x * 30 + z * 17) % 360);
            props.push_back(axioth::PrimMesh::tank(wx, wy, wz, yaw, 1.5f + (n_tank%2)*0.5f));
            ++n_tank;
          } else if (key == 2 && h >= 3 && n_tower < 5) {
            props.push_back(axioth::PrimMesh::beacon_tower(wx, wy, wz, 14.0f + (n_tower%3)*8.0f));
            ++n_tower;
          } else if (key == 3 && h >= 2 && n_crystal < 8) {
            props.push_back(axioth::PrimMesh::crystal(wx, wy + 1.5f, wz, 0.8f + (n_crystal%4)*0.35f));
            ++n_crystal;
          }
        }
      }

      // Tunnel corridor across the map (elevated archway)
      {
        float ty = 4.0f;
        float tz = map.size_z * map.cell_size * 0.35f;
        for (int i = 0; i < 14; ++i) {
          float tx = 16.0f + i * 12.0f;
          props.push_back(axioth::PrimMesh::tunnel_segment(tx, ty, tz, 11.0f, 4.5f, 0.0f));
        }
        // branch tunnel
        float bx = map.size_x * map.cell_size * 0.55f;
        for (int i = 0; i < 10; ++i) {
          float bz = 20.0f + i * 12.0f;
          props.push_back(axioth::PrimMesh::tunnel_segment(bx, ty + 1.0f, bz, 11.0f, 4.0f, 90.0f));
        }
      }

      // Portal rings floating
      {
        float cx = map.size_x * map.cell_size * 0.5f;
        float cz = map.size_z * map.cell_size * 0.65f;
        props.push_back(axioth::PrimMesh::portal_ring(cx, 18.0f, cz, 6.0f, 0.0f));
        props.push_back(axioth::PrimMesh::portal_ring(cx + 40.0f, 24.0f, cz - 30.0f, 5.0f, 35.0f));
      }

      // Extra tanks in a formation
      {
        float fx = map.size_x * map.cell_size * 0.25f;
        float fz = map.size_z * map.cell_size * 0.7f;
        float fy = map.height_at_world(fx, fz);
        for (int i = 0; i < 4; ++i) {
          props.push_back(axioth::PrimMesh::tank(fx + i * 12.0f, fy, fz, 200.0f + i * 15.0f, 1.8f));
        }
      }

      std::cout << "Props: robots=" << n_robot
                << " tanks=" << n_tank
                << " towers=" << n_tower
                << " crystals=" << n_crystal
                << " (+ tunnels & portals)\n";
    }

    // Tunnels along canyon floors
    {
      int placed = 0;
      for (int z = 2; z < map.size_z - 2 && placed < 24; ++z) {
        for (int x = 2; x < map.size_x - 2 && placed < 24; ++x) {
          if (map.height_at(x, z) > 0) continue;
          int low_n = 0;
          if (map.height_at(x+1,z) <= 1) ++low_n;
          if (map.height_at(x-1,z) <= 1) ++low_n;
          if (map.height_at(x,z+1) <= 1) ++low_n;
          if (map.height_at(x,z-1) <= 1) ++low_n;
          if (low_n < 2) continue;
          if ((x + z * 3) % 5 != 0) continue;
          float wx = (x + 0.5f) * map.cell_size;
          float wy = map.world_height_at(x, z);
          float wz = (z + 0.5f) * map.cell_size;
          float yaw = 0.0f;
          if (map.height_at(x, z+1) <= 1 && map.height_at(x, z-1) <= 1)
            yaw = 90.0f;
          props.push_back(axioth::PrimMesh::tunnel_segment(
              wx, wy, wz, map.cell_size * 0.95f, map.cell_size * 0.42f, yaw));
          ++placed;
        }
      }
      std::cout << "Canyon tunnel pieces: " << placed << "\n";
    }

    // Patrolling Tron tanks on the landscape
    std::vector<axioth::MovingTank> patrol;
    {
      auto add_patrol = [&](float cx, float cz, float hx, float hz, float spd, float sc) {
        axioth::MovingTank t;
        t.cx = cx; t.cz = cz; t.hx = hx; t.hz = hz;
        t.speed = spd; t.scale = sc;
        t.path_t = static_cast<float>(patrol.size()) * 0.17f;
        t.y = map.height_at_world(cx, cz);
        t.update(0.0f, &map);
        patrol.push_back(std::move(t));
      };
      add_patrol(world_size * 0.25f, world_size * 0.25f, 50.0f, 35.0f, 14.0f, 2.0f);
      add_patrol(world_size * 0.7f,  world_size * 0.4f,  40.0f, 40.0f, 11.0f, 1.7f);
      add_patrol(world_size * 0.5f,  world_size * 0.75f, 55.0f, 30.0f, 16.0f, 2.2f);
      std::cout << "Patrol tanks: " << patrol.size() << "\n";
    }

    axioth::Camera camera;

    const float world_size = map.size_x * map.cell_size;

    // Floating metaball cluster (Wyvill soft-objects, fixed MC)
    axioth::MetaballField mfield;
    mfield.threshold = 0.42f;
    const float mbase_x = world_size * 0.5f;
    const float mbase_y = 28.0f;
    const float mbase_z = world_size * 0.5f;
    mfield.balls = {
      {mbase_x,          mbase_y,          mbase_z,          5.5f},
      {mbase_x + 5.0f,   mbase_y + 1.5f,   mbase_z,          4.2f},
      {mbase_x - 4.0f,   mbase_y + 2.0f,   mbase_z + 3.0f,   3.8f},
      {mbase_x + 1.0f,   mbase_y - 2.5f,   mbase_z - 3.5f,   3.5f},
      {mbase_x - 2.0f,   mbase_y + 3.5f,   mbase_z - 2.0f,   3.0f},
    };
    axioth::MetaballMesh mmesh;
    auto rebuild_metaballs = [&]() {
      float minx = 1e9f, miny = 1e9f, minz = 1e9f;
      float maxx = -1e9f, maxy = -1e9f, maxz = -1e9f;
      for (const auto& b : mfield.balls) {
        // Wyvill support is exactly radius — small pad for safety
        float pad = b.radius * 1.15f;
        minx = std::min(minx, b.x - pad); maxx = std::max(maxx, b.x + pad);
        miny = std::min(miny, b.y - pad); maxy = std::max(maxy, b.y + pad);
        minz = std::min(minz, b.z - pad); maxz = std::max(maxz, b.z + pad);
      }
      mmesh.build(mfield, minx, miny, minz, maxx, maxy, maxz, 32,
                  0.55f, 0.35f, 0.75f);
    };
    rebuild_metaballs();
    float meta_time = 0.0f;

    camera.pos_x = world_size * 0.5f;
    camera.pos_y = 35.0f;
    camera.pos_z = world_size * 0.5f + 55.0f;
    camera.yaw = -90.0f;
    camera.pitch = -25.0f;
    camera.update_vectors();

    std::cout << "Controls:\n"
              << "  WASD / arrows – move, Space – up, Ctrl/C – down\n"
              << "  Mouse (TAB) – look\n"
              << "  E / F / Left mouse / Gamepad X – plant tree at look point\n"
              << "  Tree grows in a wave from the ground\n"
              << "  Floating metaball cluster drifts above the centre\n"
              << "  R – shake nearest tree in view\n"
              << "  Tron tanks patrol the landscape\n"
              << "  ESC / Start – quit\n";

    using clock = std::chrono::steady_clock;
    auto prev = clock::now();

    while (window.is_open()) {
      window.poll_events();

      auto now = clock::now();
      float dt = std::chrono::duration<float>(now - prev).count();
      prev = now;
      if (dt > 0.05f) dt = 0.05f;

      axioth::InputState in = window.sample_input(dt);
      if (in.quit) break;
      camera.apply_input(in, dt);

      if (in.plant) {
        axioth::RayHit hit = axioth::raycast_heightmap(
            map,
            camera.pos_x, camera.pos_y, camera.pos_z,
            camera.fwd_x, camera.fwd_y, camera.fwd_z);
        if (hit.hit) {
          plant_at(hit.x, hit.y, hit.z);
        } else {
          std::cout << "No ground under the crosshair\n";
        }
      }

      // R / Gamepad Y – shake nearest tree in front of the player
      static bool r_was = false;
      bool r_now = window.key_down(SDL_SCANCODE_R);
      // also check gamepad North (Y / Triangle) roughly via re-reading
      if (r_now && !r_was) {
        int best = -1;
        float best_d = 12.0f * 12.0f;
        float px = camera.pos_x + camera.fwd_x * 3.0f;
        float pz = camera.pos_z + camera.fwd_z * 3.0f;
        for (int i = 0; i < static_cast<int>(trees.size()); ++i) {
          float d2 = trees[static_cast<size_t>(i)].dist2_to(px, camera.pos_y, pz);
          // prefer trees roughly in look direction
          float to_x = trees[static_cast<size_t>(i)].root_x - camera.pos_x;
          float to_z = trees[static_cast<size_t>(i)].root_z - camera.pos_z;
          float tlen = std::sqrt(to_x*to_x + to_z*to_z) + 1e-4f;
          float align = (to_x * camera.fwd_x + to_z * camera.fwd_z) / tlen;
          if (align < 0.2f) continue;
          if (d2 < best_d) { best_d = d2; best = i; }
        }
        if (best >= 0) {
          trees[static_cast<size_t>(best)].trigger_shake(1.2f);
          std::cout << "Tree shakes\n";
        }
      }
      r_was = r_now;

      for (auto& t : trees)
        t.update(dt);
      for (auto& tank : patrol)
        tank.update(dt, &map);

      // Slow orbital motion of metaball centres
      meta_time += dt;
      {
        float t = meta_time;
        mfield.balls[0].x = mbase_x + std::sin(t * 0.35f) * 3.0f;
        mfield.balls[0].y = mbase_y + std::cos(t * 0.3f) * 2.0f;
        mfield.balls[1].x = mbase_x + 5.0f * std::cos(t * 0.4f);
        mfield.balls[1].z = mbase_z + 5.0f * std::sin(t * 0.4f);
        mfield.balls[1].y = mbase_y + 1.5f + std::sin(t * 0.55f) * 2.0f;
        mfield.balls[2].x = mbase_x - 4.0f * std::cos(t * 0.4f + 1.0f);
        mfield.balls[2].z = mbase_z + 3.0f * std::sin(t * 0.4f + 1.0f);
        mfield.balls[2].y = mbase_y + 2.0f + std::cos(t * 0.5f) * 1.8f;
        mfield.balls[3].y = mbase_y - 2.5f + std::sin(t * 0.5f + 2.0f) * 2.2f;
        mfield.balls[3].x = mbase_x + 1.0f + std::cos(t * 0.28f) * 2.5f;
        if (mfield.balls.size() > 4) {
          mfield.balls[4].y = mbase_y + 3.5f + std::sin(t * 0.45f) * 1.5f;
          mfield.balls[4].z = mbase_z - 2.0f + std::cos(t * 0.35f) * 2.0f;
        }
        static int meta_frame = 0;
        if ((++meta_frame % 4) == 0)
          rebuild_metaballs();
      }

      axioth::gl::Viewport(0, 0, window.width(), window.height());
      axioth::gl::ClearColor(0.015f, 0.02f, 0.06f, 1.0f);
      axioth::gl::Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

      float view[16], proj[16], mvp[16];
      camera.view_matrix(view);
      axioth::Camera::perspective(60.0f, window.aspect(), 0.2f, 2000.0f, proj);
      for (int c = 0; c < 4; ++c) {
        for (int r = 0; r < 4; ++r) {
          mvp[c * 4 + r] =
              proj[0 * 4 + r] * view[c * 4 + 0] +
              proj[1 * 4 + r] * view[c * 4 + 1] +
              proj[2 * 4 + r] * view[c * 4 + 2] +
              proj[3 * 4 + r] * view[c * 4 + 3];
        }
      }

      shader.use();
      shader.set_mat4("u_mvp", mvp);
      shader.set_vec3("u_light_dir", 0.35f, -0.85f, 0.25f);
      shader.set_vec3("u_ambient", 0.10f, 0.12f, 0.18f);  // darker ambient so point light reads
      shader.set_vec3("u_light_color", 0.55f, 0.55f, 0.60f);
      // Light around the player (camera)
      shader.set_vec3("u_point_pos", camera.pos_x, camera.pos_y, camera.pos_z);
      shader.set_vec3("u_point_color", 0.95f, 0.92f, 0.80f);

      land_mesh.draw();
      for (auto& t : trees)
        t.draw();
      for (auto& rob : props)
        rob.draw();
      for (auto& tank : patrol)
        tank.draw();
      mmesh.draw();

      window.swap();
    }

    for (auto& t : trees) t.mesh.destroy();
    for (auto& rob : props) rob.destroy();
    for (auto& tank : patrol) tank.destroy();
    mmesh.destroy();
    land_mesh.destroy();
  } catch (const std::exception& e) {
    std::cerr << "Fatal: " << e.what() << "\n";
    return 1;
  }

  return 0;
}
