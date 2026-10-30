// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

#include "app/window.hpp"

namespace axioth {

// Minimal free-fly camera. No external math library yet – pure floats.
struct Camera {
  float pos_x = 0.0f;
  float pos_y = 8.0f;   // start higher for the landscape
  float pos_z = 20.0f;

  float yaw   = -90.0f; // degrees, looking toward -Z
  float pitch = -20.0f;

  float move_speed = 12.0f;
  float look_speed = 0.12f; // mouse sensitivity

  float fwd_x = 0.0f, fwd_y = 0.0f, fwd_z = -1.0f;
  float right_x = 1.0f, right_y = 0.0f, right_z = 0.0f;
  float up_x = 0.0f, up_y = 1.0f, up_z = 0.0f;

  void update_vectors();
  void apply_input(const InputState& in, float dt);

  // Simple view matrix (column-major, OpenGL style) written into out[16]
  void view_matrix(float out[16]) const;
  // Simple perspective matrix
  static void perspective(float fovy_deg, float aspect, float znear, float zfar, float out[16]);
};

} // namespace axioth
