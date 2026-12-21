// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

namespace axioth::layout {

inline constexpr int cells = 192;
inline constexpr float cell_size = 8.0f;
inline constexpr float extent = cells * cell_size;
inline constexpr float center = extent * 0.5f;

} // namespace axioth::layout
