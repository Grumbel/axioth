// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2025 Ingo Ruhnke <grumbel@gmail.com>
#pragma once

// Minimal OpenGL function loader for the subset we need.
// Expand as required; keeps us independent of glad while small.

#include <SDL3/SDL.h>

using GLenum     = unsigned int;
using GLbitfield = unsigned int;
using GLfloat    = float;
using GLint      = int;
using GLsizei    = int;
using GLuint     = unsigned int;
using GLboolean  = unsigned char;
using GLchar     = char;
using GLsizeiptr = long;

#define GL_COLOR_BUFFER_BIT   0x00004000
#define GL_DEPTH_BUFFER_BIT   0x00000100
#define GL_DEPTH_TEST         0x0B71
#define GL_TRUE               1
#define GL_FALSE              0
#define GL_VERSION            0x1F02
#define GL_RENDERER           0x1F01
#define GL_VENDOR             0x1F00
#define GL_ARRAY_BUFFER       0x8892
#define GL_ELEMENT_ARRAY_BUFFER 0x8893
#define GL_STATIC_DRAW        0x88E4
#define GL_FLOAT              0x1406
#define GL_UNSIGNED_INT       0x1405
#define GL_TRIANGLES          0x0004
#define GL_FRAGMENT_SHADER    0x8B30
#define GL_VERTEX_SHADER      0x8B31
#define GL_COMPILE_STATUS     0x8B81
#define GL_LINK_STATUS        0x8B82
#define GL_INFO_LOG_LENGTH    0x8B84
#define GL_CULL_FACE          0x0B44

namespace axioth::gl {

using PFNGLCLEARCOLORPROC            = void (*)(GLfloat, GLfloat, GLfloat, GLfloat);
using PFNGLCLEARPROC                 = void (*)(GLbitfield);
using PFNGLVIEWPORTPROC              = void (*)(GLint, GLint, GLsizei, GLsizei);
using PFNGLENABLEPROC                = void (*)(GLenum);
using PFNGLGETSTRINGPROC             = const unsigned char* (*)(GLenum);
using PFNGLGENBUFFERSPROC            = void (*)(GLsizei, GLuint*);
using PFNGLBINDBUFFERPROC            = void (*)(GLenum, GLuint);
using PFNGLBUFFERDATAPROC            = void (*)(GLenum, GLsizeiptr, const void*, GLenum);
using PFNGLGENVERTEXARRAYSPROC       = void (*)(GLsizei, GLuint*);
using PFNGLBINDVERTEXARRAYPROC       = void (*)(GLuint);
using PFNGLENABLEVERTEXATTRIBARRAYPROC = void (*)(GLuint);
using PFNGLVERTEXATTRIBPOINTERPROC   = void (*)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*);
using PFNGLDRAWARRAYSPROC            = void (*)(GLenum, GLint, GLsizei);
using PFNGLDRAWELEMENTSPROC          = void (*)(GLenum, GLsizei, GLenum, const void*);
using PFNGLCREATESHADERPROC          = GLuint (*)(GLenum);
using PFNGLSHADERSOURCEPROC          = void (*)(GLuint, GLsizei, const GLchar* const*, const GLint*);
using PFNGLCOMPILESHADERPROC         = void (*)(GLuint);
using PFNGLGETSHADERIVPROC           = void (*)(GLuint, GLenum, GLint*);
using PFNGLGETSHADERINFOLOGPROC      = void (*)(GLuint, GLsizei, GLsizei*, GLchar*);
using PFNGLCREATEPROGRAMPROC         = GLuint (*)(void);
using PFNGLATTACHSHADERPROC          = void (*)(GLuint, GLuint);
using PFNGLLINKPROGRAMPROC           = void (*)(GLuint);
using PFNGLGETPROGRAMIVPROC          = void (*)(GLuint, GLenum, GLint*);
using PFNGLGETPROGRAMINFOLOGPROC     = void (*)(GLuint, GLsizei, GLsizei*, GLchar*);
using PFNGLUSEPROGRAMPROC            = void (*)(GLuint);
using PFNGLDELETESHADERPROC          = void (*)(GLuint);
using PFNGLGETUNIFORMLOCATIONPROC    = GLint (*)(GLuint, const GLchar*);
using PFNGLUNIFORMMATRIX4FVPROC      = void (*)(GLint, GLsizei, GLboolean, const GLfloat*);
using PFNGLUNIFORM1FPROC             = void (*)(GLint, GLfloat);
using PFNGLUNIFORM1IPROC             = void (*)(GLint, GLint);
using PFNGLUNIFORM3FPROC           = void (*)(GLint, GLfloat, GLfloat, GLfloat);
using PFNGLDELETEBUFFERSPROC         = void (*)(GLsizei, const GLuint*);
using PFNGLDELETEVERTEXARRAYSPROC    = void (*)(GLsizei, const GLuint*);
using PFNGLDELETEPROGRAMPROC         = void (*)(GLuint);

inline PFNGLCLEARCOLORPROC             ClearColor = nullptr;
inline PFNGLCLEARPROC                  Clear = nullptr;
inline PFNGLVIEWPORTPROC               Viewport = nullptr;
inline PFNGLENABLEPROC                 Enable = nullptr;
inline PFNGLGETSTRINGPROC              GetString = nullptr;
inline PFNGLGENBUFFERSPROC             GenBuffers = nullptr;
inline PFNGLBINDBUFFERPROC             BindBuffer = nullptr;
inline PFNGLBUFFERDATAPROC             BufferData = nullptr;
inline PFNGLGENVERTEXARRAYSPROC        GenVertexArrays = nullptr;
inline PFNGLBINDVERTEXARRAYPROC        BindVertexArray = nullptr;
inline PFNGLENABLEVERTEXATTRIBARRAYPROC EnableVertexAttribArray = nullptr;
inline PFNGLVERTEXATTRIBPOINTERPROC    VertexAttribPointer = nullptr;
inline PFNGLDRAWARRAYSPROC             DrawArrays = nullptr;
inline PFNGLDRAWELEMENTSPROC           DrawElements = nullptr;
inline PFNGLCREATESHADERPROC           CreateShader = nullptr;
inline PFNGLSHADERSOURCEPROC           ShaderSource = nullptr;
inline PFNGLCOMPILESHADERPROC          CompileShader = nullptr;
inline PFNGLGETSHADERIVPROC            GetShaderiv = nullptr;
inline PFNGLGETSHADERINFOLOGPROC       GetShaderInfoLog = nullptr;
inline PFNGLCREATEPROGRAMPROC          CreateProgram = nullptr;
inline PFNGLATTACHSHADERPROC           AttachShader = nullptr;
inline PFNGLLINKPROGRAMPROC            LinkProgram = nullptr;
inline PFNGLGETPROGRAMIVPROC           GetProgramiv = nullptr;
inline PFNGLGETPROGRAMINFOLOGPROC      GetProgramInfoLog = nullptr;
inline PFNGLUSEPROGRAMPROC             UseProgram = nullptr;
inline PFNGLDELETESHADERPROC           DeleteShader = nullptr;
inline PFNGLGETUNIFORMLOCATIONPROC     GetUniformLocation = nullptr;
inline PFNGLUNIFORMMATRIX4FVPROC       UniformMatrix4fv = nullptr;
inline PFNGLUNIFORM1FPROC              Uniform1f = nullptr;
inline PFNGLUNIFORM1IPROC              Uniform1i = nullptr;
inline PFNGLUNIFORM3FPROC              Uniform3f = nullptr;
inline PFNGLDELETEBUFFERSPROC          DeleteBuffers = nullptr;
inline PFNGLDELETEVERTEXARRAYSPROC     DeleteVertexArrays = nullptr;
inline PFNGLDELETEPROGRAMPROC          DeleteProgram = nullptr;

inline bool load() {
  auto load_fn = [](const char* name) {
    return SDL_GL_GetProcAddress(name);
  };

  ClearColor = reinterpret_cast<PFNGLCLEARCOLORPROC>(load_fn("glClearColor"));
  Clear = reinterpret_cast<PFNGLCLEARPROC>(load_fn("glClear"));
  Viewport = reinterpret_cast<PFNGLVIEWPORTPROC>(load_fn("glViewport"));
  Enable = reinterpret_cast<PFNGLENABLEPROC>(load_fn("glEnable"));
  GetString = reinterpret_cast<PFNGLGETSTRINGPROC>(load_fn("glGetString"));
  GenBuffers = reinterpret_cast<PFNGLGENBUFFERSPROC>(load_fn("glGenBuffers"));
  BindBuffer = reinterpret_cast<PFNGLBINDBUFFERPROC>(load_fn("glBindBuffer"));
  BufferData = reinterpret_cast<PFNGLBUFFERDATAPROC>(load_fn("glBufferData"));
  GenVertexArrays = reinterpret_cast<PFNGLGENVERTEXARRAYSPROC>(load_fn("glGenVertexArrays"));
  BindVertexArray = reinterpret_cast<PFNGLBINDVERTEXARRAYPROC>(load_fn("glBindVertexArray"));
  EnableVertexAttribArray = reinterpret_cast<PFNGLENABLEVERTEXATTRIBARRAYPROC>(load_fn("glEnableVertexAttribArray"));
  VertexAttribPointer = reinterpret_cast<PFNGLVERTEXATTRIBPOINTERPROC>(load_fn("glVertexAttribPointer"));
  DrawArrays = reinterpret_cast<PFNGLDRAWARRAYSPROC>(load_fn("glDrawArrays"));
  DrawElements = reinterpret_cast<PFNGLDRAWELEMENTSPROC>(load_fn("glDrawElements"));
  CreateShader = reinterpret_cast<PFNGLCREATESHADERPROC>(load_fn("glCreateShader"));
  ShaderSource = reinterpret_cast<PFNGLSHADERSOURCEPROC>(load_fn("glShaderSource"));
  CompileShader = reinterpret_cast<PFNGLCOMPILESHADERPROC>(load_fn("glCompileShader"));
  GetShaderiv = reinterpret_cast<PFNGLGETSHADERIVPROC>(load_fn("glGetShaderiv"));
  GetShaderInfoLog = reinterpret_cast<PFNGLGETSHADERINFOLOGPROC>(load_fn("glGetShaderInfoLog"));
  CreateProgram = reinterpret_cast<PFNGLCREATEPROGRAMPROC>(load_fn("glCreateProgram"));
  AttachShader = reinterpret_cast<PFNGLATTACHSHADERPROC>(load_fn("glAttachShader"));
  LinkProgram = reinterpret_cast<PFNGLLINKPROGRAMPROC>(load_fn("glLinkProgram"));
  GetProgramiv = reinterpret_cast<PFNGLGETPROGRAMIVPROC>(load_fn("glGetProgramiv"));
  GetProgramInfoLog = reinterpret_cast<PFNGLGETPROGRAMINFOLOGPROC>(load_fn("glGetProgramInfoLog"));
  UseProgram = reinterpret_cast<PFNGLUSEPROGRAMPROC>(load_fn("glUseProgram"));
  DeleteShader = reinterpret_cast<PFNGLDELETESHADERPROC>(load_fn("glDeleteShader"));
  GetUniformLocation = reinterpret_cast<PFNGLGETUNIFORMLOCATIONPROC>(load_fn("glGetUniformLocation"));
  UniformMatrix4fv = reinterpret_cast<PFNGLUNIFORMMATRIX4FVPROC>(load_fn("glUniformMatrix4fv"));
  Uniform1f = reinterpret_cast<PFNGLUNIFORM1FPROC>(load_fn("glUniform1f"));
  Uniform1i = reinterpret_cast<PFNGLUNIFORM1IPROC>(load_fn("glUniform1i"));
  Uniform3f = reinterpret_cast<PFNGLUNIFORM3FPROC>(load_fn("glUniform3f"));
  DeleteBuffers = reinterpret_cast<PFNGLDELETEBUFFERSPROC>(load_fn("glDeleteBuffers"));
  DeleteVertexArrays = reinterpret_cast<PFNGLDELETEVERTEXARRAYSPROC>(load_fn("glDeleteVertexArrays"));
  DeleteProgram = reinterpret_cast<PFNGLDELETEPROGRAMPROC>(load_fn("glDeleteProgram"));

  return ClearColor && Clear && Viewport && Enable && GetString &&
         GenBuffers && BindBuffer && BufferData &&
         GenVertexArrays && BindVertexArray && EnableVertexAttribArray && VertexAttribPointer &&
         DrawArrays && DrawElements && CreateShader && ShaderSource && CompileShader &&
         GetShaderiv && GetShaderInfoLog && CreateProgram && AttachShader &&
         LinkProgram && GetProgramiv && GetProgramInfoLog && UseProgram &&
         DeleteShader && GetUniformLocation && UniformMatrix4fv && Uniform1f && Uniform1i && Uniform3f &&
         DeleteBuffers && DeleteVertexArrays && DeleteProgram;
}

} // namespace axioth::gl
