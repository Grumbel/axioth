// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ingo Ruhnke <grumbel@gmail.com>
#include "render/environment.hpp"
#include "render/camera.hpp"
#include "world/layout.hpp"
#include <cmath>

#include <stdexcept>
#include <string>

namespace axioth {
namespace {

constexpr char sky_vertex[] = R"(
#version 330 core
uniform vec3 u_forward, u_right, u_up;
out vec3 v_ray;

void main() {
  // Oversized triangle at the far plane. Scale the camera basis by the
  // frustum half-extents so the same direction always sees the same sky.
  vec2 p = vec2(gl_VertexID == 1 ? 3 : -1, gl_VertexID == 2 ? 3 : -1);
  v_ray = u_forward + p.x * u_right + p.y * u_up;
  gl_Position = vec4(p, 0.999999, 1.0);
}
)";

constexpr char atmosphere[] = R"(
#version 330 core
const vec3 horizon = vec3(1.0, 0.43, 0.37);
const vec3 haze = vec3(0.47, 0.22, 0.60);

vec3 twilight(float y) {
  float h = max(0.0, y);
  vec3 color = mix(vec3(0.026, 0.016, 0.105), vec3(0.20, 0.095, 0.405),
                   exp(-h * 4.0));
  color = mix(color, vec3(0.86, 0.16, 0.47), exp(-h * 10.0));
  return mix(color, horizon, exp(-h * 34.0));
}
uniform float u_time;

vec3 stars(vec3 ray) {
  // A sparse 3D lattice avoids seams at the poles of the sky.
  vec3 p = ray * 64.0;
  vec3 cell = floor(p);
  vec3 seed = fract(cell * vec3(0.1031, 0.1030, 0.0973));
  seed += dot(seed, seed.yxz + 33.33);
  float id = fract((seed.x + seed.y) * seed.z);
  vec3 jitter = fract(seed.xyz * seed.zxy + seed.yxz) - 0.5;
  vec3 delta = fract(p) - (0.5 + 0.52 * jitter);
  delta -= dot(delta, ray) * ray;
  float px = max(length(dFdy(p)), 0.001);
  float d = length(delta) / px;
  float light = smoothstep(0.82, 1.0, id);
  float twinkle = 0.84 + 0.16 * sin(2.2 * u_time + 546.0 * id);
  float spark = exp(-1.9 * d*d) + 0.13 * exp(-0.2 * d*d);
  if (id > 0.991) {
    vec2 q = abs(delta.xy) / px;
    spark += 0.85 * exp(-min(q.x, q.y) * 3.2 - d * 0.45);
  }
  return mix(vec3(0.48, 0.72, 1.0), vec3(1.0, 0.87, 0.72), fract(id*74.0))
       * spark * light * twinkle * smoothstep(0.02, 0.22, ray.y);
}

float band(float r, float start, float stop, float aa) {
  return smoothstep(start-aa, start+aa, r) - smoothstep(stop-aa, stop+aa, r);
}

vec3 planet(vec3 sky, vec3 ray) {
  // Unit sphere and coplanar annuli in the same ray coordinates. This
  // keeps the near half of the rings in front of the limb as we turn.
  const vec3 center = vec3(-2.80, 1.32, -6.9);
  vec3 axis = normalize(vec3(-0.49, 1.0, 0.04));
  vec3 sun = normalize(vec3(-0.68, 0.70, 0.25));
  float t = dot(center, ray);
  vec3 offset = t * ray - center;
  float r = length(offset);
  float aa = max(fwidth(r), 0.001);
  float plane = dot(ray, axis);
  float tr = dot(center, axis) / max(plane, 0.001);
  vec3 hit = tr * ray - center;
  float radius = length(hit);
  float w = clamp(0.65 * fwidth(radius), 0.001, 0.05);
  if (t <= 0.0 || r > 2.6) return sky;

  sky += vec3(0.33, 0.10, 0.12) * exp(-4.3 * abs(r - 1.0));
  float front = t - sqrt(max(0.0, 1.0-r*r));
  vec3 n = normalize(front * ray - center);
  float lat = dot(n, axis);
  float belts = 0.5 + 0.5 * sin(lat * 31.0 + 1.7 * sin(lat * 8.0));
  vec3 paint = mix(vec3(0.91, 0.18, 0.34), vec3(1.0, 0.84, 0.46),
                   smoothstep(-0.6, 0.86, lat));
  paint += 0.075 * belts + 0.045 * sin(lat * 102.0);
  float light = smoothstep(-0.38, 0.92, dot(n, sun));
  vec3 globe = mix(vec3(0.18, 0.045, 0.32), paint, light);
  globe += vec3(0.92, 0.48, 0.30) * pow(r, 10.0) * (0.32 + 0.58 * light);
  sky = mix(sky, globe, 1.0 - smoothstep(1.0-aa, 1.0+aa, r));

  if (r >= 1.0 || tr < front) {
    float rings = 0.45 * band(radius, 1.23, 1.32, w)
                + 0.92 * band(radius, 1.36, 1.65, w)
                + 0.70 * band(radius, 1.72, 1.82, w)
                + 0.92 * band(radius, 1.91, 1.94, w);
    vec3 dust = mix(vec3(0.99, 0.44, 0.61), vec3(1.0, 0.91, 0.65),
                    0.55 + 0.35 * sin(radius*42.0));
    float shade = length(hit - min(dot(hit, sun), 0.0) * sun);
    sky = mix(sky, dust * (0.46 + 0.54 * smoothstep(0.95, 1.05, shade)), rings);
  }
  return sky;
}

vec3 sky_color(vec3 ray) {
  vec3 sky = planet(twilight(ray.y) + stars(ray), ray);
  return mix(vec3(0.04, 0.02, 0.15), sky, smoothstep(-0.24, 0.0, ray.y));
}
)";

constexpr char sky_fragment[] = R"(
in vec3 v_ray;
out vec4 frag_color;
void main() {
  frag_color = vec4(sky_color(normalize(v_ray)), 1.0);
}
)";

constexpr char scene_vertex[] = R"(
#version 330 core
layout(location = 0) in vec3 a_pos;
layout(location = 1) in vec3 a_normal;
layout(location = 2) in vec3 a_color;
uniform mat4 u_mvp, u_pose;
uniform int u_material;
uniform float u_phase;
uniform vec3 u_offset;
out vec3 v_color, v_normal, v_world_pos, v_local;
void main() {
  v_color = a_color;
  v_local = a_pos;
  v_normal = a_normal;
  v_world_pos = a_pos;
  if (u_material == 3) {
    // A lateral wave travels from head to tail. Transform the normal
    // by the inverse transpose of the local shear before banking.
    float s = (2.25 - a_pos.x) / 8.0;
    float wave = 7.0*s - u_phase;
    float dz = 1.48*s*s*sin(wave);
    float slope = -1.48/8.0 * (2.0*s*sin(wave) + 7.0*s*s*cos(wave));
    v_world_pos = (u_pose * vec4(a_pos + vec3(0,0,dz), 1.0)).xyz;
    v_normal = mat3(u_pose) * (a_normal - vec3(slope*a_normal.z, 0, 0));
  } else if (u_material == 4) {
    v_world_pos = (u_pose * vec4(a_pos, 1.0)).xyz;
    v_normal = mat3(u_pose) * a_normal;
  }
  v_world_pos += u_offset;
  gl_Position = u_mvp * vec4(v_world_pos, 1.0);
}
)";

constexpr char scene_fragment[] = R"(
in vec3 v_color, v_normal, v_world_pos, v_local;
uniform float u_phase;
uniform vec3 u_eye;
uniform float u_cell_size;
uniform int u_shadow_count;
uniform mat4 u_shadows[8];
uniform int u_material;
out vec4 frag_color;

// Pixel-sized lines on the actual terrain triangles. Fade each axis
// independently before it becomes too compressed to sample.
float grid(vec2 uv) {
  vec2 span = max(fwidth(uv), vec2(0.00001));
  vec2 d = abs(fract(uv + 0.5) - 0.5) / span;
  vec2 line = (1.0 - smoothstep(0.0, 1.05, d))
            * (1.0 - smoothstep(0.12, 0.55, span));
  return max(line.x, line.y);
}

void main() {
  vec3 to_eye = u_eye - v_world_pos;
  float dist = length(to_eye);
  vec3 view = to_eye / max(dist, 0.0001);
  vec3 n = normalize(v_normal);
  if (u_material == 3 && dot(n, view) < 0.0) n = -n;
  vec3 sun = normalize(vec3(-0.55, 0.78, -0.42));
  float diffuse = max(dot(n, sun), 0.0);
  float facing = max(dot(n, view), 0.0);
  float lamp = max(1.0 - dist/55.0, 0.0);
  vec3 light = vec3(0.32, 0.30, 0.53) + vec3(1.0, 0.78, 0.67)*diffuse;
  light += vec3(1.0, 0.94, 0.84) * facing * lamp*lamp;
  vec3 lit = v_color * light;
  if (u_material == 1) {
    float edge = grid(v_world_pos.xz / u_cell_size);
    float altitude = smoothstep(0.0, 45.0, v_world_pos.y);
    vec3 neon = mix(vec3(0.08, 0.86, 1.0), vec3(0.55, 0.36, 1.0), altitude);
    neon = mix(neon, vec3(1.0, 0.54, 0.78), smoothstep(44.0, 88.0, v_world_pos.y));
    lit = lit * vec3(0.82, 0.84, 0.94) + vec3(0.02, 0.018, 0.08);
    lit += neon * edge * (0.85 - altitude * 0.40);
    for (int i = 0; i < u_shadow_count; ++i) {
      vec3 local = (u_shadows[i] * vec4(v_world_pos,1.0)).xyz;
      vec2 d = max(abs(local.xz - vec2(0.13,0.10)) - vec2(1.40,0.92), vec2(0));
      float shade = 1.0 - smoothstep(0.0,0.63,length(d));
      lit *= 1.0 - 0.78*shade*(1.0-smoothstep(80.0,100.0,dist));
    }
  } else if (u_material == 2) {
    // A classic two-hemisphere chrome environment with a reflected grid.
    vec3 ray = reflect(-view, n);
    float lines = grid(ray.xz / max(0.03, -ray.y) * 1.8);
    vec3 floor_color = vec3(0.09, 0.04, 0.23) + vec3(0.17, 0.38, 0.67)*lines;
    lit = mix(floor_color, twilight(ray.y * 0.56) * 1.48, smoothstep(-0.15, 0.0, ray.y));
    lit += vec3(0.5, 0.64, 1.0) * pow(1.0-facing, 3.0);
    lit += vec3(1.0, 0.96, 0.8) * pow(max(dot(ray, sun), 0.0), 42.0);
  } else if (u_material == 3) {
    float gloss = max(dot(reflect(-view, n), normalize(vec3(-0.5, 0.8, 0.36))), 0.0);
    lit = v_color * (vec3(0.56, 0.47, 0.52) + 0.43*facing + 0.42*diffuse);
    lit += vec3(0.9, 0.95, 1.0)*pow(gloss, 42.0);
    lit += vec3(0.74, 0.62, 0.42)*pow(1.0-facing, 3.0);
  } else if (u_material == 4) {
    float gloss = pow(max(dot(reflect(-view,n), sun), 0.0), 24.0);
    lit = lit*0.80 + vec3(0.52,0.66,0.93)*gloss + v_color*0.15;
    // Bright trim is self-lit. Route the moving tread pattern around
    // both track pods in local space, with the upper run moving forward.
    if (max(max(v_color.r,v_color.g),v_color.b) > 1.0)
      lit = v_color;
    if (abs(v_local.z) > 0.76 && abs(v_local.z) < 1.19 && v_local.y < 0.84) {
      vec2 p = v_local.xy - vec2(0,0.42);
      float end = max(abs(p.x)-1.34,0.0);
      float arc = clamp(p.x,-1.34,1.34) + sign(p.x)*0.42*atan(end,abs(p.y)+0.0001);
      const float halfBelt = 2.68 + 0.42*3.14159265;
      float belt = p.y > 0.0 ? arc : halfBelt-arc;
      float pad = abs(fract((belt-u_phase)*18.0/halfBelt)-0.5);
      lit += vec3(0.11,0.14,0.21)*smoothstep(0.13,0.24,pad);
    }
  } else {
    lit += 0.22 * v_color * pow(1.0-facing, 2.0);
  }
  float range = length(to_eye.xz);
  float fog = 1.0 - exp(-0.000009 * range*range);
  lit = mix(lit, mix(haze, horizon, smoothstep(160.0, 520.0, range)), fog);
  if (range > 440.0)
    lit = mix(lit, sky_color(-view), smoothstep(440.0, 600.0, range));
  frag_color = vec4(lit, 1.0);
}
)";

} // namespace

Environment::Environment() {
  if (!m_sky.load(sky_vertex, (std::string(atmosphere) + sky_fragment).c_str()) ||
      !m_scene.load(scene_vertex, (std::string(atmosphere) + scene_fragment).c_str()))
    throw std::runtime_error("Failed to compile environment shaders");
  gl::GenVertexArrays(1, &m_empty_vao);
}

Environment::~Environment() {
  gl::DeleteVertexArrays(1, &m_empty_vao);
}

void Environment::begin(const float* mvp, const Camera& camera, float cell_size, float time) {
  m_x = camera.pos_x;
  m_z = camera.pos_z;
  m_scene.use();
  m_scene.set_mat4("u_mvp", mvp);
  m_scene.set_vec3("u_eye", camera.pos_x, camera.pos_y, camera.pos_z);
  m_scene.set_float("u_time", time);
  m_scene.set_float("u_cell_size", cell_size);
}

bool Environment::place(float x, float z, float radius) {
  // Entire chunks change copies only outside the visible range.
  float ox = std::round((m_x-x)/layout::extent)*layout::extent;
  float oz = std::round((m_z-z)/layout::extent)*layout::extent;
  float dx = x+ox-m_x, dz = z+oz-m_z;
  float limit = 600.0f + radius;
  if (dx*dx + dz*dz > limit*limit) return false;
  m_scene.set_vec3("u_offset", ox, 0, oz);
  return true;
}

void Environment::material(Material type) {
  m_scene.set_int("u_material", static_cast<int>(type));
}

void Environment::tank_shadows(const float* inverse_poses, int count) {
  m_scene.set_int("u_shadow_count", count);
  if (count)
    gl::UniformMatrix4fv(gl::GetUniformLocation(m_scene.id(), "u_shadows[0]"),
                        count, GL_FALSE, inverse_poses);
}

void Environment::pose(const float* pose, float phase) {
  m_scene.set_mat4("u_pose", pose);
  m_scene.set_float("u_phase", phase);
}

void Environment::draw_sky(const Camera& c, const float* projection, float time) {
  m_sky.use();
  m_sky.set_vec3("u_right", c.right_x/projection[0], c.right_y/projection[0], c.right_z/projection[0]);
  m_sky.set_vec3("u_up", c.up_x/projection[5], c.up_y/projection[5], c.up_z/projection[5]);
  m_sky.set_vec3("u_forward", c.fwd_x, c.fwd_y, c.fwd_z);
  m_sky.set_float("u_time", time);
  gl::BindVertexArray(m_empty_vao);
  gl::DrawArrays(GL_TRIANGLES, 0, 3);
  gl::BindVertexArray(0);
}

} // namespace axioth
