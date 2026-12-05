#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>

#ifdef _WIN32
#define CETUS_GLAPI __stdcall
#else
#define CETUS_GLAPI
#endif

namespace cetus::gl {

using GLenum = uint32_t;
using GLuint = uint32_t;
using GLint = int32_t;
using GLsizei = int32_t;
using GLchar = char;
using GLcharPtr = const GLchar*;
using GLvoid = void;
using GLboolean = uint8_t;
using GLbitfield = uint32_t;
using GLfloat = float;
using GLclampf = float;
using GLintptr = intptr_t;
using GLsizeiptr = size_t;

constexpr GLenum GL_FALSE = 0;
constexpr GLenum GL_TRUE = 1;
constexpr GLenum GL_NO_ERROR = 0;
constexpr GLenum GL_POINTS = 0x0000;
constexpr GLenum GL_COLOR_BUFFER_BIT = 0x00004000;
constexpr GLenum GL_DEPTH_BUFFER_BIT = 0x00000100;
constexpr GLenum GL_FRONT = 0x0404;
constexpr GLenum GL_BACK = 0x0405;
constexpr GLenum GL_CULL_FACE = 0x0B44;
constexpr GLenum GL_DEPTH_TEST = 0x0B71;
constexpr GLenum GL_BLEND = 0x0BE2;
constexpr GLenum GL_SCISSOR_TEST = 0x0C11;
constexpr GLenum GL_TRUE_CULL = 1;
constexpr GLenum GL_SRC_ALPHA = 0x0302;
constexpr GLenum GL_ONE_MINUS_SRC_ALPHA = 0x0303;
constexpr GLenum GL_LESS = 0x0201;
constexpr GLenum GL_FLOAT = 0x1406;
constexpr GLenum GL_UNSIGNED_BYTE = 0x1401;
constexpr GLenum GL_RGBA = 0x1908;
constexpr GLenum GL_RGBA8 = 0x8058;
constexpr GLenum GL_DEPTH_COMPONENT = 0x1902;
constexpr GLenum GL_DEPTH_COMPONENT24 = 0x81A6;
constexpr GLenum GL_TEXTURE_2D = 0x0DE1;
constexpr GLenum GL_TEXTURE_MAG_FILTER = 0x2800;
constexpr GLenum GL_TEXTURE_MIN_FILTER = 0x2801;
constexpr GLenum GL_TEXTURE_WRAP_S = 0x2802;
constexpr GLenum GL_TEXTURE_WRAP_T = 0x2803;
constexpr GLenum GL_LINEAR = 0x2601;
constexpr GLenum GL_CLAMP_TO_EDGE = 0x812F;
constexpr GLenum GL_TEXTURE0 = 0x84C0;
constexpr GLenum GL_ARRAY_BUFFER = 0x8892;
constexpr GLenum GL_STATIC_DRAW = 0x88E4;
constexpr GLenum GL_DYNAMIC_DRAW = 0x88E8;
constexpr GLenum GL_VERTEX_SHADER = 0x8B31;
constexpr GLenum GL_FRAGMENT_SHADER = 0x8B30;
constexpr GLenum GL_COMPILE_STATUS = 0x8B81;
constexpr GLenum GL_LINK_STATUS = 0x8B82;
constexpr GLenum GL_INFO_LOG_LENGTH = 0x8B84;
constexpr GLenum GL_FRAMEBUFFER = 0x8D40;
constexpr GLenum GL_RENDERBUFFER = 0x8D41;
constexpr GLenum GL_COLOR_ATTACHMENT0 = 0x8CE0;
constexpr GLenum GL_DEPTH_ATTACHMENT = 0x8D00;
constexpr GLenum GL_FRAMEBUFFER_COMPLETE = 0x8CD5;
constexpr GLenum GL_UNPACK_ALIGNMENT = 0x0CF5;
constexpr GLenum GL_PACK_ALIGNMENT = 0x0D05;
constexpr GLenum GL_TRIANGLES = 0x0004;

#define CETUS_GL_FUNCTIONS(X) \
    X(glGetIntegerv, void, (GLenum, GLint*)) \
    X(glGetError, GLenum, ()) \
    X(glFinish, void, ()) \
    X(glViewport, void, (GLint, GLint, GLsizei, GLsizei)) \
    X(glScissor, void, (GLint, GLint, GLsizei, GLsizei)) \
    X(glEnable, void, (GLenum)) \
    X(glDisable, void, (GLenum)) \
    X(glClearColor, void, (GLclampf, GLclampf, GLclampf, GLclampf)) \
    X(glClearDepth, void, (GLclampf)) \
    X(glClear, void, (GLbitfield)) \
    X(glBlendFunc, void, (GLenum, GLenum)) \
    X(glDepthFunc, void, (GLenum)) \
    X(glDepthMask, void, (GLboolean)) \
    X(glPixelStorei, void, (GLenum, GLint)) \
    X(glGenBuffers, void, (GLsizei, GLuint*)) \
    X(glBindBuffer, void, (GLenum, GLuint)) \
    X(glBufferData, void, (GLenum, GLsizeiptr, const GLvoid*, GLenum)) \
    X(glBufferSubData, void, (GLenum, GLintptr, GLsizeiptr, const GLvoid*)) \
    X(glDeleteBuffers, void, (GLsizei, const GLuint*)) \
    X(glGenVertexArrays, void, (GLsizei, GLuint*)) \
    X(glBindVertexArray, void, (GLuint)) \
    X(glDeleteVertexArrays, void, (GLsizei, const GLuint*)) \
    X(glEnableVertexAttribArray, void, (GLuint)) \
    X(glVertexAttribPointer, void, (GLuint, GLint, GLenum, GLboolean, GLsizei, const GLvoid*)) \
    X(glCreateShader, GLuint, (GLenum)) \
    X(glShaderSource, void, (GLuint, GLsizei, const GLchar* const*, const GLint*)) \
    X(glCompileShader, void, (GLuint)) \
    X(glGetShaderiv, void, (GLuint, GLenum, GLint*)) \
    X(glGetShaderInfoLog, void, (GLuint, GLsizei, GLsizei*, GLchar*)) \
    X(glDeleteShader, void, (GLuint)) \
    X(glCreateProgram, GLuint, ()) \
    X(glAttachShader, void, (GLuint, GLuint)) \
    X(glLinkProgram, void, (GLuint)) \
    X(glGetProgramiv, void, (GLuint, GLenum, GLint*)) \
    X(glGetProgramInfoLog, void, (GLuint, GLsizei, GLsizei*, GLchar*)) \
    X(glUseProgram, void, (GLuint)) \
    X(glDeleteProgram, void, (GLuint)) \
    X(glGetUniformLocation, GLint, (GLuint, const GLchar*)) \
    X(glUniform1i, void, (GLint, GLint)) \
    X(glGenTextures, void, (GLsizei, GLuint*)) \
    X(glBindTexture, void, (GLenum, GLuint)) \
    X(glActiveTexture, void, (GLenum)) \
    X(glTexImage2D, void, (GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const GLvoid*)) \
    X(glTexSubImage2D, void, (GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const GLvoid*)) \
    X(glTexParameteri, void, (GLenum, GLenum, GLint)) \
    X(glDeleteTextures, void, (GLsizei, const GLuint*)) \
    X(glGenFramebuffers, void, (GLsizei, GLuint*)) \
    X(glBindFramebuffer, void, (GLenum, GLuint)) \
    X(glFramebufferTexture2D, void, (GLenum, GLenum, GLenum, GLuint, GLint)) \
    X(glCheckFramebufferStatus, GLenum, (GLenum)) \
    X(glDeleteFramebuffers, void, (GLsizei, const GLuint*)) \
    X(glGenRenderbuffers, void, (GLsizei, GLuint*)) \
    X(glBindRenderbuffer, void, (GLenum, GLuint)) \
    X(glRenderbufferStorage, void, (GLenum, GLenum, GLsizei, GLsizei)) \
    X(glFramebufferRenderbuffer, void, (GLenum, GLenum, GLenum, GLuint)) \
    X(glDeleteRenderbuffers, void, (GLsizei, const GLuint*)) \
    X(glReadPixels, void, (GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, GLvoid*)) \
    X(glDrawArrays, void, (GLenum, GLint, GLsizei))

#define CETUS_GL_FN(name, ret, ...) using PFN_##name = ret (CETUS_GLAPI *)__VA_ARGS__;
CETUS_GL_FUNCTIONS(CETUS_GL_FN)
#undef CETUS_GL_FN

struct Functions {
#define CETUS_GL_MEMBER(name, ret, ...) PFN_##name name = nullptr;
    CETUS_GL_FUNCTIONS(CETUS_GL_MEMBER)
#undef CETUS_GL_MEMBER
};

using GetProcAddressFn = std::function<void*(const char* name)>;
bool loadFunctions(Functions& out, GetProcAddressFn proc);

} // namespace cetus::gl
