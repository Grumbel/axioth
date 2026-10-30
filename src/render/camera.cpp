// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#include "render/camera.hpp"

#include <cmath>
#include <algorithm>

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

  // right = normalize(cross(fwd, world_up))  world_up = (0,1,0)
  right_x = -fwd_z;
  right_y =  0.0f;
  right_z =  fwd_x;

  const float rlen = std::sqrt(right_x*right_x + right_y*right_y + right_z*right_z);
  if (rlen > 1e-6f) {
    right_x /= rlen; right_y /= rlen; right_z /= rlen;
  }

  // up = cross(right, fwd)
  up_x = right_y * fwd_z - right_z * fwd_y;
  up_y = right_z * fwd_x - right_x * fwd_z;
  up_z = right_x * fwd_y - right_y * fwd_x;
}

void Camera::apply_mouse(float dx, float dy) {
  yaw   += dx * look_speed;
  pitch -= dy * look_speed;
  update_vectors();
}

void Camera::apply_keyboard(float dt, bool forward, bool back, bool left, bool right,
                            bool up, bool down) {
  const float speed = move_speed * dt;

  if (forward) {
    pos_x += fwd_x * speed;
    pos_y += fwd_y * speed;
    pos_z += fwd_z * speed;
  }
  if (back) {
    pos_x -= fwd_x * speed;
    pos_y -= fwd_y * speed;
    pos_z -= fwd_z * speed;
  }
  if (right) {
    pos_x += right_x * speed;
    pos_y += right_y * speed;
    pos_z += right_z * speed;
  }
  if (left) {
    pos_x -= right_x * speed;
    pos_y -= right_y * speed;
    pos_z -= right_z * speed;
  }
  if (up) {
    pos_y += speed;
  }
  if (down) {
    pos_y -= speed;
  }
}

} // namespace axioth
