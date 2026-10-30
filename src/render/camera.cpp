// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#include "render/camera.hpp"

#include <cmath>
#include <algorithm>
#include <cstring>

namespace axioth {

namespace {
  constexpr float kPi = 3.14159265358979323846f;
  float to_rad(float deg) { return deg * (kPi / 180.0f); }
}

void Camera::update_vectors() {
  pitch = std::clamp(pitch, -89.0f, 89.0f);

  const float yaw_r   = to_rad(yaw);
  const float pitch_r = to_rad(pitch);

  fwd_x = std::cos(yaw_r) * std::cos(pitch_r);
  fwd_y = std::sin(pitch_r);
  fwd_z = std::sin(yaw_r) * std::cos(pitch_r);

  const float flen = std::sqrt(fwd_x*fwd_x + fwd_y*fwd_y + fwd_z*fwd_z);
  if (flen > 1e-6f) {
    fwd_x /= flen; fwd_y /= flen; fwd_z /= flen;
  }

  right_x = -fwd_z;
  right_y =  0.0f;
  right_z =  fwd_x;

  const float rlen = std::sqrt(right_x*right_x + right_y*right_y + right_z*right_z);
  if (rlen > 1e-6f) {
    right_x /= rlen; right_y /= rlen; right_z /= rlen;
  }

  up_x = right_y * fwd_z - right_z * fwd_y;
  up_y = right_z * fwd_x - right_x * fwd_z;
  up_z = right_x * fwd_y - right_y * fwd_x;
}

void Camera::apply_input(const InputState& in, float dt) {
  // Look
  yaw   += in.look_x * look_speed;
  pitch -= in.look_y * look_speed;
  update_vectors();

  // Move
  const float speed = move_speed * dt;
  pos_x += (right_x * in.move_x + fwd_x * in.move_z) * speed;
  pos_y += (in.move_y) * speed; // world up for vertical, classic free-fly
  pos_z += (right_z * in.move_x + fwd_z * in.move_z) * speed;
}

void Camera::view_matrix(float out[16]) const {
  // Look-at style: eye = pos, center = pos + fwd, up = up
  // Column-major
  // R = right, U = up, F = -fwd (OpenGL looks down -Z)
  const float fx = -fwd_x, fy = -fwd_y, fz = -fwd_z;
  // Orthonormal basis already computed
  // view = [ R.x  U.x  F.x  0 ]
  //        [ R.y  U.y  F.y  0 ]
  //        [ R.z  U.z  F.z  0 ]
  //        [ -dot(R,eye) -dot(U,eye) -dot(F,eye) 1 ]

  out[0]  = right_x;
  out[1]  = up_x;
  out[2]  = fx;
  out[3]  = 0.0f;

  out[4]  = right_y;
  out[5]  = up_y;
  out[6]  = fy;
  out[7]  = 0.0f;

  out[8]  = right_z;
  out[9]  = up_z;
  out[10] = fz;
  out[11] = 0.0f;

  out[12] = -(right_x * pos_x + right_y * pos_y + right_z * pos_z);
  out[13] = -(up_x * pos_x + up_y * pos_y + up_z * pos_z);
  out[14] = -(fx * pos_x + fy * pos_y + fz * pos_z);
  out[15] = 1.0f;
}

void Camera::perspective(float fovy_deg, float aspect, float znear, float zfar, float out[16]) {
  const float f = 1.0f / std::tan(to_rad(fovy_deg) * 0.5f);
  std::memset(out, 0, 16 * sizeof(float));
  out[0]  = f / aspect;
  out[5]  = f;
  out[10] = (zfar + znear) / (znear - zfar);
  out[11] = -1.0f;
  out[14] = (2.0f * zfar * znear) / (znear - zfar);
}

} // namespace axioth
