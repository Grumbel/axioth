// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#include "render/shader.hpp"
#include <iostream>
#include <vector>

namespace axioth {

bool Shader::load(const char* vert_src, const char* frag_src) {
  destroy();

  auto compile = [](GLenum type, const char* src) -> GLuint {
    GLuint s = gl::CreateShader(type);
    gl::ShaderSource(s, 1, &src, nullptr);
    gl::CompileShader(s);
    GLint ok = 0;
    gl::GetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
      GLint len = 0;
      gl::GetShaderiv(s, GL_INFO_LOG_LENGTH, &len);
      std::vector<char> log(static_cast<size_t>(std::max(len, 1)));
      gl::GetShaderInfoLog(s, len, nullptr, log.data());
      std::cerr << "Shader compile error:\n" << log.data() << "\n";
      gl::DeleteShader(s);
      return 0;
    }
    return s;
  };

  GLuint vs = compile(GL_VERTEX_SHADER, vert_src);
  GLuint fs = compile(GL_FRAGMENT_SHADER, frag_src);
  if (!vs || !fs) {
    if (vs) gl::DeleteShader(vs);
    if (fs) gl::DeleteShader(fs);
    return false;
  }

  m_id = gl::CreateProgram();
  gl::AttachShader(m_id, vs);
  gl::AttachShader(m_id, fs);
  gl::LinkProgram(m_id);
  gl::DeleteShader(vs);
  gl::DeleteShader(fs);

  GLint ok = 0;
  gl::GetProgramiv(m_id, GL_LINK_STATUS, &ok);
  if (!ok) {
    GLint len = 0;
    gl::GetProgramiv(m_id, GL_INFO_LOG_LENGTH, &len);
    std::vector<char> log(static_cast<size_t>(std::max(len, 1)));
    gl::GetProgramInfoLog(m_id, len, nullptr, log.data());
    std::cerr << "Shader link error:\n" << log.data() << "\n";
    destroy();
    return false;
  }
  return true;
}

void Shader::destroy() {
  if (m_id) { gl::DeleteProgram(m_id); m_id = 0; }
}

void Shader::use() const {
  gl::UseProgram(m_id);
}

void Shader::set_mat4(const char* name, const float* m) const {
  GLint loc = gl::GetUniformLocation(m_id, name);
  if (loc >= 0)
    gl::UniformMatrix4fv(loc, 1, GL_FALSE, m);
}

void Shader::set_float(const char* name, float value) const {
  gl::Uniform1f(gl::GetUniformLocation(m_id, name), value);
}

void Shader::set_int(const char* name, int value) const {
  gl::Uniform1i(gl::GetUniformLocation(m_id, name), value);
}

void Shader::set_vec3(const char* name, float x, float y, float z) const {
  GLint loc = gl::GetUniformLocation(m_id, name);
  if (loc >= 0 && gl::Uniform3f)
    gl::Uniform3f(loc, x, y, z);
}

} // namespace axioth
