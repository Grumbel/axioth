// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ingo Ruhnke <grumbel@gmail.com>
#include "procedural/tank.hpp"

#include <glm/glm.hpp>
#include <array>
#include <algorithm>

namespace axioth {
namespace {

using glm::vec3;
using Section = std::array<vec3,8>;
constexpr vec3 carbon{0.036f,0.055f,0.13f};
constexpr vec3 steel{0.21f,0.29f,0.45f};

void panel(MeshBuilder& mesh, vec3 a, vec3 b, vec3 c, vec3 d, vec3 color) {
  vec3 n = glm::normalize(glm::cross(b-a,c-a));
  unsigned k = static_cast<unsigned>(mesh.verts.size());
  for (auto p : {a,b,c,d})
    mesh.verts.push_back({p.x,p.y,p.z, n.x,n.y,n.z, color.r,color.g,color.b});
  mesh.indices.insert(mesh.indices.end(), {k,k+1,k+2,k,k+2,k+3});
}

// Octagonal sections with independently adjustable bevels. Winding
// follows the extrusion axis, so recessed bands can use the same loft.
Section section(vec3 center, vec3 u, vec3 v, float bevel) {
  vec3 a = u - glm::normalize(u)*bevel;
  vec3 b = v - glm::normalize(v)*bevel;
  return {center+u+b, center+a+v, center-a+v, center-u+b,
          center-u-b, center-a-v, center+a-v, center+u-b};
}

void loft(MeshBuilder& mesh, const Section& a, const Section& b, vec3 color) {
  for (int i = 0; i < 8; ++i) {
    int j = (i+1)%8;
    panel(mesh, a[i],a[j],b[j],b[i], color);
  }
}

void cap(MeshBuilder& mesh, const Section& s, vec3 color) {
  for (int i = 1; i < 7; i += 2)
    panel(mesh,s[0],s[i],s[i+1],s[i+2],color);
}

Section deck(float x, float y, float length, float width, float bevel) {
  return section({x,y,0}, {length,0,0}, {0,0,-width}, bevel);
}

void track(MeshBuilder& mesh, float side, vec3 paint, vec3 light) {
  auto ring = [=](float z, float r) {
    return section({0,0.42f,side*z}, {side*(1.34f+r),0,0}, {0,r,0}, r*0.68f);
  };
  auto inner = ring(0.69f,0.42f);
  auto edge = ring(1.19f,0.42f);
  auto rim = ring(1.26f,0.33f);
  auto inset = ring(1.26f,0.28f);
  auto well = ring(1.22f,0.245f);
  loft(mesh,inner,edge,carbon);
  loft(mesh,edge,rim,paint);
  loft(mesh,rim,inset,light);
  loft(mesh,inset,well,steel);
  cap(mesh,well,carbon);
  std::reverse(inner.begin(), inner.end());
  cap(mesh,inner,steel);

  for (int i = -3; i <= 3; ++i) {
    auto disc = [=](float z, float r) {
      return section({i*0.432f,0.42f,side*z}, {side*r,0,0}, {0,r,0}, 0.58f*r);
    };
    loft(mesh,disc(1.22f,0.197f),disc(1.25f,0.16f),steel);
    cap(mesh,disc(1.25f,0.16f),paint);
    cap(mesh,disc(1.254f,0.068f),light);
  }

  // Overhanging fenders, vents, running lights and tail lamps.
  mesh.add_box(0,0.91f,side*0.98f, 1.49f,0.085f,0.31f, paint.r,paint.g,paint.b);
  for (int i = 0; i < 6; ++i)
    mesh.add_box(-1.32f+0.115f*i,1.0f,side*0.99f, 0.032f,0.016f,0.20f, 0.03f,0.04f,0.09f);
  mesh.add_box(1.51f,0.91f,side*0.98f, 0.048f,0.061f,0.23f, 1.8f,1.9f,1.5f);
  mesh.add_box(-1.51f,0.91f,side*0.98f, 0.04f,0.055f,0.20f, 2.4f,0.12f,0.08f);
}

} // namespace

TankModel make_tank(bool amber) {
  vec3 paint = amber ? vec3{0.93f,0.34f,0.095f} : vec3{0.10f,0.54f,0.78f};
  vec3 light = amber ? vec3{2.6f,1.19f,0.14f} : vec3{0.16f,1.85f,2.4f};
  MeshBuilder body;
  for (float side : {-1.0f,1.0f}) track(body,side,paint,light);

  auto keel = deck(0,0.21f,1.33f,0.77f,0.24f);
  auto belt = deck(0.05f,0.59f,1.77f,0.86f,0.27f);
  auto top = deck(-0.15f,1.02f,1.20f,0.75f,0.20f);
  loft(body,keel,belt,steel);
  loft(body,belt,top,paint);
  cap(body,top,paint);
  std::reverse(keel.begin(),keel.end());
  cap(body,keel,carbon);
  body.add_box(1.815f,0.59f,0, 0.025f,0.04f,0.57f, light.r,light.g,light.b);
  loft(body,deck(0,1.02f,0.60f,0.60f,0.35f),deck(0,1.15f,0.60f,0.60f,0.35f),carbon);

  MeshBuilder gun;
  auto base = deck(-0.09f,1.14f,0.91f,0.70f,0.30f);
  auto lip = deck(-0.09f,1.26f,0.94f,0.73f,0.30f);
  auto visor = deck(-0.09f,1.33f,0.94f,0.73f,0.30f);
  auto roof = deck(-0.18f,1.80f,0.64f,0.50f,0.22f);
  loft(gun,base,lip,steel);
  loft(gun,lip,visor,light);
  loft(gun,visor,roof,paint);
  cap(gun,roof,paint);
  std::reverse(base.begin(),base.end());
  cap(gun,base,carbon);
  gun.add_box(-0.32f,1.85f,0, 0.32f,0.05f,0.34f, 0.13f,0.21f,0.33f);
  gun.add_box(-0.11f,1.94f,0, 0.08f,0.06f,0.24f, light.r,light.g,light.b);

  auto barrel = [](float x, float r) {
    return section({x,1.52f,0}, {0,r,0}, {0,0,r}, r*0.58f);
  };
  loft(gun,barrel(0.45f,0.215f),barrel(1.08f,0.16f),steel);
  loft(gun,barrel(1.08f,0.16f),barrel(1.15f,0.13f),light);
  loft(gun,barrel(1.15f,0.13f),barrel(2.42f,0.103f),steel);
  loft(gun,barrel(2.42f,0.103f),barrel(2.52f,0.175f),light);
  loft(gun,barrel(2.52f,0.175f),barrel(2.92f,0.175f),paint);
  loft(gun,barrel(2.92f,0.175f),barrel(2.92f,0.104f),steel);
  cap(gun,barrel(2.92f,0.104f),carbon);
  return {PrimMesh::from_builder(body), PrimMesh::from_builder(gun)};
}

} // namespace axioth
