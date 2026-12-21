// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

#include "procedural/primitives.hpp"
#include <array>

namespace axioth {

// The same meshes are shared by all schools. Local +X points at the nose.
std::array<PrimMesh, 3> make_koi();

} // namespace axioth
