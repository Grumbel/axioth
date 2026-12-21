// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

#include <vector>

namespace axioth {

struct Heightmap;
struct PrimMesh;

void build_tunnels(const Heightmap& map, std::vector<PrimMesh>& props);

} // namespace axioth
