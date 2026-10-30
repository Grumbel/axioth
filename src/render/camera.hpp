// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

namespace axioth {

// Minimal free-fly camera. No external math library yet – pure floats.
// Later we can switch to glm once the dependency is in the flake.
struct Camera {
  float pos_x = 0.0f;
  float pos_y = 1.6f;   // roughly eye height
  float pos_z = 5.0f;

  float yaw   = -90.0f; // degrees, looking toward -Z
  float pitch = 0.0f;

  float move_speed = 5.0f;
  float look_speed = 0.15f;

  float fwd_x = 0.0f, fwd_y = 0.0f, fwd_z = -1.0f;
  float right_x = 1.0f, right_y = 0.0f, right_z = 0.0f;
  float up_x = 0.0f, up_y = 1.0f, up_z = 0.0f;

  void update_vectors();
  void apply_mouse(float dx, float dy);
  void apply_keyboard(float dt, bool forward, bool back, bool left, bool right,
                      bool up, bool down);
};

} // namespace axioth
