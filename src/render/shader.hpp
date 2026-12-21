// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

#include "render/gl_loader.hpp"

namespace axioth {

class Shader {
public:
  Shader() = default;
  ~Shader() { destroy(); }

  Shader(const Shader&) = delete;
  Shader& operator=(const Shader&) = delete;

  bool load(const char* vert_src, const char* frag_src);
  void destroy();
  void use() const;
  void set_mat4(const char* name, const float* m) const;
  void set_float(const char* name, float value) const;
  void set_int(const char* name, int value) const;
  void set_vec3(const char* name, float x, float y, float z) const;

  unsigned id() const { return m_id; }

private:
  unsigned m_id = 0;
};

} // namespace axioth
