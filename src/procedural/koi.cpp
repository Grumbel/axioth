// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ingo Ruhnke <grumbel@gmail.com>
#include "procedural/koi.hpp"

#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <cmath>

namespace axioth {
namespace {

using glm::vec3;

struct Palette {
  vec3 scales, fins, tips;
};

constexpr vec3 pearl{1.0f, 0.94f, 0.79f};
constexpr vec3 ink{0.036f, 0.018f, 0.09f};

void vertex(MeshBuilder& mesh, vec3 p, vec3 n, vec3 c) {
  mesh.verts.push_back({p.x, p.y, p.z, n.x, n.y, n.z, c.r, c.g, c.b});
}

// Join adjacent elliptical sections around the spine, with a single
// vertex at each pole. The paint follows the surface as the fish bends.
template<typename Paint>
void spindle(MeshBuilder& mesh, vec3 center, vec3 radii, float taper,
             int sections, int sides, Paint paint) {
  unsigned start = static_cast<unsigned>(mesh.verts.size());
  for (int i = 0; i <= sections; ++i) {
    float a = glm::pi<float>() * i / sections;
    float x = -std::cos(a);
    float radius = std::sin(a) * (1.0f + taper * x);
    float slope = -x * (1.0f + taper*x) + taper * std::sin(a)*std::sin(a);
    bool pole = i == 0 || i == sections;
    for (int j = 0; j < (pole ? 1 : sides); ++j) {
      float b = glm::two_pi<float>() * j / sides;
      vec3 radial{0, std::cos(b), std::sin(b)};
      vec3 p = vec3{x, 0, 0} + radial * (pole ? 0.0f : radius);
      vec3 n = vec3{-slope, 0, 0} + radial * std::sin(a);
      vertex(mesh, center + p * radii, glm::normalize(n / radii), paint(p));
    }
  }

  auto index = [&](int i, int j) {
    if (i == 0) return start;
    return start + 1 + (i-1)*sides + (i == sections ? 0 : j % sides);
  };
  for (int i = 0; i < sections; ++i) {
    for (int j = 0; j < sides; ++j) {
      unsigned a = index(i,j), b = index(i,j+1);
      unsigned c = index(i+1,j), d = index(i+1,j+1);
      if (a != b) mesh.indices.insert(mesh.indices.end(), {a,b,c});
      if (c != d) mesh.indices.insert(mesh.indices.end(), {b,d,c});
    }
  }
}

// A fan of pleated rays with a bright edge. The two sides of each fin
// share the surface, and are lit from the visible side in the shader.
template<typename Surface>
void fan(MeshBuilder& mesh, Palette palette, Surface surface) {
  constexpr int rays = 12, steps = 8;
  for (int ray = 0; ray < rays; ++ray) {
    unsigned base = static_cast<unsigned>(mesh.verts.size());
    float u = static_cast<float>(ray) / rays;
    float v = static_cast<float>(ray+1) / rays;
    for (int i = 0; i <= steps; ++i) {
      float t = static_cast<float>(i) / steps;
      vec3 a = surface(u,t), b = surface(v,t);
      vec3 along = surface(u,t+0.001f) - surface(u,t-0.001f);
      vec3 n = glm::normalize(glm::cross(along, b-a));
      vec3 color = glm::mix(palette.fins, palette.tips, t*t);
      if (ray % 2) color *= 0.73f;
      if (i == steps || ray == 0) color = palette.tips;
      vertex(mesh, a, n, color);
      vertex(mesh, b, n, color);
      if (i > 0) {
        unsigned k = base + (i-1)*2;
        mesh.indices.insert(mesh.indices.end(), {k,k+2,k+1, k+1,k+2,k+3});
      }
    }
  }
}

PrimMesh fish(Palette palette) {
  MeshBuilder mesh;
  spindle(mesh, {-0.30f,0,0}, {2.55f,0.94f,0.74f}, 0.54f, 44, 28,
          [&](vec3 p) {
    // Uneven saddles of lacquer over a pale belly.
    float x = p.x + 0.10f*std::sin(5*p.y + 2*p.z) + 0.07f*std::sin(8*p.z);
    if (p.y < -0.75f || (x > 0.18f && x < 0.46f) || x < -0.73f) return pearl;
    if (x < -0.29f && x > -0.51f) return ink;
    return palette.scales;
  });

  spindle(mesh, {2.20f,-0.175f,0}, {0.074f,0.058f,0.235f}, 0, 8, 12,
          [](vec3) { return ink; });

  for (float side : {-1.0f, 1.0f}) {
    // Whiskers curve back past the lower jaw and taper to a gold tip.
    constexpr int steps = 14, sides = 6;
    unsigned base = static_cast<unsigned>(mesh.verts.size());
    for (int i = 0; i <= steps; ++i) {
      float t = static_cast<float>(i)/steps;
      vec3 p{2.14f - 1.12f*t*t, -0.22f - 0.83f*t, side*(0.18f + 0.92f*t)};
      vec3 axis = glm::normalize(vec3{-2.24f*t, -0.83f, side*0.92f});
      vec3 right = glm::normalize(glm::cross(axis, vec3{0,1,0}));
      for (int j = 0; j < sides; ++j) {
        float a = glm::two_pi<float>()*j/sides;
        vec3 n = std::cos(a)*right + std::sin(a)*glm::cross(axis, right);
        vertex(mesh, p + (0.044f - 0.026f*t)*n, n, glm::mix(palette.fins, palette.tips, t));
        if (i > 0) {
          unsigned k = base + (i-1)*sides + j;
          unsigned l = base + (i-1)*sides + (j+1)%sides;
          mesh.indices.insert(mesh.indices.end(), {k,l,k+sides, l,l+sides,k+sides});
        }
      }
    }

    // Bulging glass eyes with a dark pupil, gold rim and catchlight.
    auto eye = [&](vec3 offset, vec3 size, vec3 color) {
      offset.z *= side;
      spindle(mesh, offset, size, 0.0f, 10, 14, [=](vec3) { return color; });
    };
    eye({1.56f,0.16f,0.65f}, {0.26f,0.26f,0.18f}, {1,0.77f,0.16f});
    eye({1.60f,0.16f,0.71f}, {0.197f,0.20f,0.164f}, ink);
    eye({1.68f,0.23f,0.84f}, {0.052f,0.052f,0.041f}, {1.5f,1.5f,1.5f});

    // Each half of the forked tail narrows into a trailing streamer.
    fan(mesh, palette, [=](float u, float t) {
      float length = 1.45f + 1.52f * u*u;
      float spread = (0.32f + 1.48f*u) * t + 0.25f * std::sin(4.0f*t);
      return vec3{-2.49f - length*t, side*(0.23f*u + spread),
                  0.14f*std::sin(4.0f*t + 1.4f*u)};
    });
    // Swept pectoral fins.
    fan(mesh, palette, [=](float u, float t) {
      return vec3{0.88f - 0.60f*u - (0.8f+1.25f*u)*t,
                  -0.20f - 0.68f*t + 0.32f*std::sin(4*t+u),
                  side*(0.51f + t*(1.60f-1.10f*u*u))};
    });
  }
  fan(mesh, palette, [](float u, float t) {
    return vec3{0.79f - 2.64f*u - 0.95f*t,
                0.86f - 0.70f*u + t*(0.84f - 0.69f*u),
                0.08f*t*std::sin(6*u)};
  });
  return PrimMesh::from_builder(mesh);
}

} // namespace

std::array<PrimMesh, 3> make_koi() {
  return {{
    fish({{1.0f,0.22f,0.045f}, {1.0f,0.095f,0.10f}, {1.0f,0.82f,0.18f}}),
    fish({{0.05f,0.78f,0.94f}, {0.14f,0.24f,1.0f}, {0.22f,1.0f,0.91f}}),
    fish({{1.0f,0.66f,0.05f}, {1.0f,0.26f,0.02f}, {1.0f,0.95f,0.56f}})
  }};
}

} // namespace axioth
