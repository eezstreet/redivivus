// A minimal OpenGL 3.3 loader for the Windows renderer. Everything is resolved at run time from
// opengl32.dll (1.1 entry points) and wglGetProcAddress (the rest), so the game does not link
// opengl32 and does not depend on GL headers beyond what is declared here.
#pragma once

#if defined(_WIN32)

#include <stddef.h>
#include <stdint.h>

namespace D2GL3 {

typedef unsigned int GLenum;
typedef unsigned int GLuint;
typedef int GLint;
typedef int GLsizei;
typedef unsigned int GLbitfield;
typedef float GLfloat;
typedef unsigned char GLubyte;
typedef char GLchar;
typedef unsigned char GLboolean;
typedef ptrdiff_t GLsizeiptr;
typedef ptrdiff_t GLintptr;

enum : GLenum {
    GL_ZERO = 0, GL_ONE = 1,
    GL_LINES = 0x0001, GL_TRIANGLES = 0x0004,
    GL_SRC_COLOR = 0x0300, GL_SRC_ALPHA = 0x0302, GL_ONE_MINUS_SRC_ALPHA = 0x0303,
    GL_PACK_ALIGNMENT = 0x0D05, GL_UNPACK_ALIGNMENT = 0x0CF5,
    GL_BLEND = 0x0BE2, GL_SCISSOR_TEST = 0x0C11, GL_DEPTH_TEST = 0x0B71,
    GL_TEXTURE_3D = 0x806F, GL_TEXTURE_WRAP_R = 0x8072, GL_RGB16F = 0x881B,
    GL_TEXTURE_2D = 0x0DE1, GL_TEXTURE_2D_ARRAY = 0x8C1A, GL_MAX_ARRAY_TEXTURE_LAYERS = 0x88FF,
    GL_UNSIGNED_BYTE = 0x1401, GL_FLOAT = 0x1406,
    GL_RGB = 0x1907, GL_RGBA = 0x1908, GL_RED = 0x1903,
    GL_RENDERER = 0x1F01, GL_VERSION = 0x1F02,
    GL_NEAREST = 0x2600, GL_LINEAR = 0x2601,
    GL_TEXTURE_MAG_FILTER = 0x2800, GL_TEXTURE_MIN_FILTER = 0x2801,
    GL_TEXTURE_WRAP_S = 0x2802, GL_TEXTURE_WRAP_T = 0x2803,
    GL_CLAMP_TO_EDGE = 0x812F,
    GL_RGBA8 = 0x8058, GL_R8 = 0x8229,
    GL_TEXTURE0 = 0x84C0,
    GL_ARRAY_BUFFER = 0x8892, GL_STREAM_DRAW = 0x88E0,
    GL_FRAGMENT_SHADER = 0x8B30, GL_VERTEX_SHADER = 0x8B31,
    GL_COMPILE_STATUS = 0x8B81, GL_LINK_STATUS = 0x8B82, GL_INFO_LOG_LENGTH = 0x8B84,
    GL_READ_FRAMEBUFFER = 0x8CA8, GL_DRAW_FRAMEBUFFER = 0x8CA9, GL_FRAMEBUFFER = 0x8D40,
    GL_COLOR_ATTACHMENT0 = 0x8CE0, GL_FRAMEBUFFER_COMPLETE = 0x8CD5,
    GL_COLOR_BUFFER_BIT = 0x4000,
};

#define REDIVIVUS_GL_APIENTRY __stdcall

// X(return type, name without the gl prefix, (arguments))
#define REDIVIVUS_GL_FUNCS_11(X) \
    X(void, Clear, (GLbitfield mask)) \
    X(void, Finish, (void)) \
    X(void, ClearColor, (GLfloat r, GLfloat g, GLfloat b, GLfloat a)) \
    X(void, Viewport, (GLint x, GLint y, GLsizei w, GLsizei h)) \
    X(void, Scissor, (GLint x, GLint y, GLsizei w, GLsizei h)) \
    X(void, Enable, (GLenum cap)) \
    X(void, Disable, (GLenum cap)) \
    X(void, BlendFunc, (GLenum sfactor, GLenum dfactor)) \
    X(void, ReadPixels, (GLint x, GLint y, GLsizei w, GLsizei h, GLenum format, GLenum type, void* data)) \
    X(void, PixelStorei, (GLenum pname, GLint param)) \
    X(void, GenTextures, (GLsizei n, GLuint* textures)) \
    X(void, DeleteTextures, (GLsizei n, const GLuint* textures)) \
    X(void, BindTexture, (GLenum target, GLuint texture)) \
    X(void, TexImage2D, (GLenum target, GLint level, GLint internalformat, GLsizei w, GLsizei h, GLint border, GLenum format, GLenum type, const void* data)) \
    X(void, TexSubImage2D, (GLenum target, GLint level, GLint x, GLint y, GLsizei w, GLsizei h, GLenum format, GLenum type, const void* data)) \
    X(void, TexParameteri, (GLenum target, GLenum pname, GLint param)) \
    X(void, GetIntegerv, (GLenum pname, GLint* data)) \
    X(void, DrawArrays, (GLenum mode, GLint first, GLsizei count)) \
    X(const GLubyte*, GetString, (GLenum name)) \
    X(GLenum, GetError, (void))

#define REDIVIVUS_GL_FUNCS_3X(X) \
    X(GLuint, CreateShader, (GLenum type)) \
    X(void, ShaderSource, (GLuint shader, GLsizei count, const GLchar* const* string, const GLint* length)) \
    X(void, CompileShader, (GLuint shader)) \
    X(void, GetShaderiv, (GLuint shader, GLenum pname, GLint* params)) \
    X(void, GetShaderInfoLog, (GLuint shader, GLsizei bufSize, GLsizei* length, GLchar* infoLog)) \
    X(void, DeleteShader, (GLuint shader)) \
    X(GLuint, CreateProgram, (void)) \
    X(void, AttachShader, (GLuint program, GLuint shader)) \
    X(void, LinkProgram, (GLuint program)) \
    X(void, GetProgramiv, (GLuint program, GLenum pname, GLint* params)) \
    X(void, GetProgramInfoLog, (GLuint program, GLsizei bufSize, GLsizei* length, GLchar* infoLog)) \
    X(void, UseProgram, (GLuint program)) \
    X(void, DeleteProgram, (GLuint program)) \
    X(GLint, GetUniformLocation, (GLuint program, const GLchar* name)) \
    X(void, Uniform1i, (GLint location, GLint v0)) \
    X(void, Uniform2f, (GLint location, GLfloat v0, GLfloat v1)) \
    X(void, Uniform3f, (GLint location, GLfloat v0, GLfloat v1, GLfloat v2)) \
    X(void, Uniform4f, (GLint location, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3)) \
    X(void, GenVertexArrays, (GLsizei n, GLuint* arrays)) \
    X(void, BindVertexArray, (GLuint array)) \
    X(void, DeleteVertexArrays, (GLsizei n, const GLuint* arrays)) \
    X(void, GenBuffers, (GLsizei n, GLuint* buffers)) \
    X(void, BindBuffer, (GLenum target, GLuint buffer)) \
    X(void, BufferData, (GLenum target, GLsizeiptr size, const void* data, GLenum usage)) \
    X(void, BufferSubData, (GLenum target, GLintptr offset, GLsizeiptr size, const void* data)) \
    X(void, DeleteBuffers, (GLsizei n, const GLuint* buffers)) \
    X(void, EnableVertexAttribArray, (GLuint index)) \
    X(void, VertexAttribPointer, (GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void* pointer)) \
    X(void, GenFramebuffers, (GLsizei n, GLuint* framebuffers)) \
    X(void, BindFramebuffer, (GLenum target, GLuint framebuffer)) \
    X(void, FramebufferTexture2D, (GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level)) \
    X(GLenum, CheckFramebufferStatus, (GLenum target)) \
    X(void, DeleteFramebuffers, (GLsizei n, const GLuint* framebuffers)) \
    X(void, BlitFramebuffer, (GLint sx0, GLint sy0, GLint sx1, GLint sy1, GLint dx0, GLint dy0, GLint dx1, GLint dy1, GLbitfield mask, GLenum filter)) \
    X(void, ActiveTexture, (GLenum texture)) \
    X(void, Uniform1f, (GLint location, GLfloat v0)) \
    X(void, TexImage3D, (GLenum target, GLint level, GLint internalformat, GLsizei w, GLsizei h, GLsizei d, GLint border, GLenum format, GLenum type, const void* data)) \
    X(void, TexSubImage3D, (GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei w, GLsizei h, GLsizei d, GLenum format, GLenum type, const void* data))

namespace gl {
#define X(ret, name, args) typedef ret(REDIVIVUS_GL_APIENTRY* PFN_##name) args; extern PFN_##name name;
REDIVIVUS_GL_FUNCS_11(X)
REDIVIVUS_GL_FUNCS_3X(X)
#undef X
}  // namespace gl

// Creates a 3.3 core context on the window's DC (the window class must be CS_OWNDC), makes it
// current, and loads every function above. Returns false and fills szError on failure.
struct Context {
    void* hDC;     // HDC
    void* hGLRC;   // HGLRC
};
bool CreateContext(void* hWnd /*HWND*/, Context* pOut, char* szError, size_t nErrorSize);
void DestroyContext(Context* pContext, void* hWnd);
// 0 = no vsync, 1 = vsync. A no-op when the driver has no swap-control extension.
void SetSwapInterval(int nInterval);
bool SwapContextBuffers(const Context& rContext);

}  // namespace D2GL3

#endif  // _WIN32
