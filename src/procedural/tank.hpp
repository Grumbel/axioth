// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

#include "procedural/primitives.hpp"

namespace axioth {

struct TankModel {
  PrimMesh chassis, turret;
};

// Local +X is the nose. Both pieces share the turret pivot at XZ = 0.
TankModel make_tank(bool amber);

} // namespace axioth
