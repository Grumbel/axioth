// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

#include "app/window.hpp"

namespace axioth {

struct Camera {
  float pos_x = 0.0f;
  float pos_y = 8.0f;
  float pos_z = 20.0f;

  float yaw   = -90.0f;
  float pitch = -20.0f;

  float move_speed = 12.0f;

  float fwd_x = 0.0f, fwd_y = 0.0f, fwd_z = -1.0f;
  float right_x = 1.0f, right_y = 0.0f, right_z = 0.0f;
  float up_x = 0.0f, up_y = 1.0f, up_z = 0.0f;

  void update_vectors();
  // in.look_x / look_y are already degrees of rotation for this frame
  void apply_input(const InputState& in, float dt);

  void view_matrix(float out[16]) const;
  static void perspective(float fovy_deg, float aspect, float znear, float zfar, float out[16]);
};

} // namespace axioth
