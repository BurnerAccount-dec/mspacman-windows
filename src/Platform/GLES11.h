// The OpenGL ES 1.1 functions the game calls, as pointers filled in at start-up. On Android they came from
// libGLESv1_CM.so; here they come from the desktop OpenGL driver, whose compatibility profile has every one of them
// (the OES framebuffer, mipmap and matrix palette functions under their core, EXT or ARB names).
// System GL headers are not used, so these names cannot clash with them; the values below are Khronos' own.
#pragma once
#include <cstddef>

#if defined(_WIN32)
#define GL_APIENTRY __stdcall
#else
#define GL_APIENTRY
#endif

typedef unsigned int GLenum;
typedef unsigned char GLboolean;
typedef unsigned int GLbitfield;
typedef int GLint;
typedef int GLsizei;
typedef unsigned int GLuint;
typedef float GLfloat;
typedef float GLclampf;
typedef unsigned char GLubyte;
typedef std::ptrdiff_t GLintptr;
typedef std::ptrdiff_t GLsizeiptr;

// the values the game uses
#define GL_POINTS                       0x0000
#define GL_LINES                        0x0001
#define GL_LINE_STRIP                   0x0003
#define GL_TRIANGLES                    0x0004
#define GL_TRIANGLE_STRIP               0x0005
#define GL_ZERO                         0
#define GL_ONE                          1
#define GL_SRC_COLOR                    0x0300
#define GL_SRC_ALPHA                    0x0302
#define GL_ONE_MINUS_SRC_ALPHA          0x0303
#define GL_DST_ALPHA                    0x0304
#define GL_DST_COLOR                    0x0306
#define GL_NEVER                        0x0200
#define GL_LESS                         0x0201
#define GL_EQUAL                        0x0202
#define GL_LEQUAL                       0x0203
#define GL_GREATER                      0x0204
#define GL_GEQUAL                       0x0206
#define GL_ALWAYS                       0x0207
#define GL_FRONT                        0x0404
#define GL_BACK                         0x0405
#define GL_CULL_FACE                    0x0B44
#define GL_LIGHTING                     0x0B50
#define GL_COLOR_MATERIAL               0x0B57
#define GL_FOG                          0x0B60
#define GL_DEPTH_TEST                   0x0B71
#define GL_STENCIL_TEST                 0x0B90
#define GL_ALPHA_TEST                   0x0BC0
#define GL_BLEND                        0x0BE2
#define GL_SCISSOR_TEST                 0x0C11
#define GL_PERSPECTIVE_CORRECTION_HINT  0x0C50
#define GL_UNPACK_ALIGNMENT             0x0CF5
#define GL_TEXTURE_2D                   0x0DE1
#define GL_NICEST                       0x1102
#define GL_UNSIGNED_BYTE                0x1401
#define GL_SHORT                        0x1402
#define GL_UNSIGNED_SHORT               0x1403
#define GL_FLOAT                        0x1406
#define GL_INVERT                       0x150A
#define GL_MODELVIEW                    0x1700
#define GL_PROJECTION                   0x1701
#define GL_TEXTURE                      0x1702
#define GL_VERSION                      0x1F02
#define GL_EXTENSIONS                   0x1F03
#define GL_KEEP                         0x1E00
#define GL_REPLACE                      0x1E01
#define GL_INCR                         0x1E02
#define GL_DECR                         0x1E03
#define GL_MODULATE                     0x2100
#define GL_TEXTURE_ENV_MODE             0x2200
#define GL_TEXTURE_ENV                  0x2300
#define GL_NEAREST                      0x2600
#define GL_LINEAR                       0x2601
#define GL_NEAREST_MIPMAP_NEAREST       0x2700
#define GL_LINEAR_MIPMAP_NEAREST        0x2701
#define GL_NEAREST_MIPMAP_LINEAR        0x2702
#define GL_LINEAR_MIPMAP_LINEAR         0x2703
#define GL_TEXTURE_MAG_FILTER           0x2800
#define GL_TEXTURE_MIN_FILTER           0x2801
#define GL_TEXTURE_WRAP_S               0x2802
#define GL_TEXTURE_WRAP_T               0x2803
#define GL_REPEAT                       0x2901
#define GL_DEPTH_BUFFER_BIT             0x0100
#define GL_COLOR_BUFFER_BIT             0x4000
#define GL_VERTEX_ARRAY                 0x8074
#define GL_NORMAL_ARRAY                 0x8075
#define GL_COLOR_ARRAY                  0x8076
#define GL_TEXTURE_COORD_ARRAY          0x8078
#define GL_CLAMP_TO_EDGE                0x812F
#define GL_GENERATE_MIPMAP              0x8191
#define GL_GENERATE_MIPMAP_HINT         0x8192
#define GL_TEXTURE0                     0x84C0
#define GL_MAX_TEXTURE_UNITS            0x84E2
#define GL_COMBINE                      0x8570
#define GL_COMBINE_RGB                  0x8571
#define GL_COMBINE_ALPHA                0x8572
#define GL_SRC0_RGB                     0x8580
#define GL_SRC1_RGB                     0x8581
#define GL_PREVIOUS                     0x8578
#define GL_PRIMARY_COLOR                0x8577
#define GL_SRC0_ALPHA                   0x8588
#define GL_SRC1_ALPHA                   0x8589
#define GL_OPERAND0_RGB                 0x8590
#define GL_OPERAND1_RGB                 0x8591
#define GL_OPERAND0_ALPHA               0x8598
#define GL_OPERAND1_ALPHA               0x8599
#define GL_NUM_COMPRESSED_TEXTURE_FORMATS 0x86A2
#define GL_COMPRESSED_TEXTURE_FORMATS   0x86A3
#define GL_WEIGHT_ARRAY_OES             0x86AD
#define GL_DOT3_RGB                     0x86AE
#define GL_MATRIX_PALETTE_OES           0x8840
#define GL_MAX_PALETTE_MATRICES_OES     0x8842
#define GL_MATRIX_INDEX_ARRAY_OES       0x8844
#define GL_ARRAY_BUFFER                 0x8892
#define GL_STATIC_DRAW                  0x88E4
#define GL_DYNAMIC_DRAW                 0x88E8
#define GL_FRAMEBUFFER_COMPLETE_OES     0x8CD5
#define GL_COLOR_ATTACHMENT0_OES        0x8CE0
#define GL_FRAMEBUFFER_OES              0x8D40
#define GL_RENDERBUFFER_OES             0x8D41
#define GL_ETC1_RGB8_OES                0x8D64
#define GL_INVALID_ENUM                 0x0500
#define GL_INVALID_VALUE                0x0501

namespace GLES11 {

extern void (GL_APIENTRY *glActiveTexture)(GLenum texture);
extern void (GL_APIENTRY *glAlphaFunc)(GLenum func, GLclampf ref);
extern void (GL_APIENTRY *glBindBuffer)(GLenum target, GLuint buffer);
extern void (GL_APIENTRY *glBindFramebufferOES)(GLenum target, GLuint framebuffer);
extern void (GL_APIENTRY *glBindRenderbufferOES)(GLenum target, GLuint renderbuffer);
extern void (GL_APIENTRY *glBindTexture)(GLenum target, GLuint texture);
extern void (GL_APIENTRY *glBlendFunc)(GLenum sfactor, GLenum dfactor);
extern void (GL_APIENTRY *glBufferData)(GLenum target, GLsizeiptr size, const void *data, GLenum usage);
extern void (GL_APIENTRY *glBufferSubData)(GLenum target, GLintptr offset, GLsizeiptr size, const void *data);
extern GLenum (GL_APIENTRY *glCheckFramebufferStatusOES)(GLenum target);
extern void (GL_APIENTRY *glClear)(GLbitfield mask);
extern void (GL_APIENTRY *glClearColor)(GLclampf red, GLclampf green, GLclampf blue, GLclampf alpha);
extern void (GL_APIENTRY *glClearStencil)(GLint s);
extern void (GL_APIENTRY *glClientActiveTexture)(GLenum texture);
extern void (GL_APIENTRY *glColor4f)(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha);
extern void (GL_APIENTRY *glColorMask)(GLboolean red, GLboolean green, GLboolean blue, GLboolean alpha);
extern void (GL_APIENTRY *glColorPointer)(GLint size, GLenum type, GLsizei stride, const void *pointer);
extern void (GL_APIENTRY *glCompressedTexImage2D)(GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height, GLint border, GLsizei imageSize, const void *data);
extern void (GL_APIENTRY *glCopyTexSubImage2D)(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint x, GLint y, GLsizei width, GLsizei height);
extern void (GL_APIENTRY *glCullFace)(GLenum mode);
extern void (GL_APIENTRY *glDeleteBuffers)(GLsizei n, const GLuint *buffers);
extern void (GL_APIENTRY *glDeleteFramebuffersOES)(GLsizei n, const GLuint *framebuffers);
extern void (GL_APIENTRY *glDeleteRenderbuffersOES)(GLsizei n, const GLuint *renderbuffers);
extern void (GL_APIENTRY *glDeleteTextures)(GLsizei n, const GLuint *textures);
extern void (GL_APIENTRY *glDepthFunc)(GLenum func);
extern void (GL_APIENTRY *glDepthMask)(GLboolean flag);
extern void (GL_APIENTRY *glDisable)(GLenum cap);
extern void (GL_APIENTRY *glDisableClientState)(GLenum array);
extern void (GL_APIENTRY *glDrawElements)(GLenum mode, GLsizei count, GLenum type, const void *indices);
extern void (GL_APIENTRY *glEnable)(GLenum cap);
extern void (GL_APIENTRY *glEnableClientState)(GLenum array);
extern void (GL_APIENTRY *glFramebufferTexture2DOES)(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level);
extern void (GL_APIENTRY *glGenBuffers)(GLsizei n, GLuint *buffers);
extern void (GL_APIENTRY *glGenFramebuffersOES)(GLsizei n, GLuint *framebuffers);
extern void (GL_APIENTRY *glGenTextures)(GLsizei n, GLuint *textures);
extern void (GL_APIENTRY *glGenerateMipmapOES)(GLenum target);
extern GLenum (GL_APIENTRY *glGetError)();
extern void (GL_APIENTRY *glGetIntegerv)(GLenum pname, GLint *params);
extern const GLubyte *(GL_APIENTRY *glGetString)(GLenum name);
extern void (GL_APIENTRY *glHint)(GLenum target, GLenum mode);
extern void (GL_APIENTRY *glLineWidth)(GLfloat width);
extern void (GL_APIENTRY *glLoadIdentity)();
extern void (GL_APIENTRY *glLoadMatrixf)(const GLfloat *m);
extern void (GL_APIENTRY *glMatrixIndexPointerOES)(GLint size, GLenum type, GLsizei stride, const void *pointer);
extern void (GL_APIENTRY *glMatrixMode)(GLenum mode);
extern void (GL_APIENTRY *glNormalPointer)(GLenum type, GLsizei stride, const void *pointer);
extern void (GL_APIENTRY *glPixelStorei)(GLenum pname, GLint param);
extern void (GL_APIENTRY *glPointSize)(GLfloat size);
extern void (GL_APIENTRY *glScissor)(GLint x, GLint y, GLsizei width, GLsizei height);
extern void (GL_APIENTRY *glStencilFunc)(GLenum func, GLint ref, GLuint mask);
extern void (GL_APIENTRY *glStencilMask)(GLuint mask);
extern void (GL_APIENTRY *glStencilOp)(GLenum fail, GLenum zfail, GLenum zpass);
extern void (GL_APIENTRY *glTexCoordPointer)(GLint size, GLenum type, GLsizei stride, const void *pointer);
extern void (GL_APIENTRY *glTexEnvf)(GLenum target, GLenum pname, GLfloat param);
extern void (GL_APIENTRY *glTexEnvi)(GLenum target, GLenum pname, GLint param);
extern void (GL_APIENTRY *glTexImage2D)(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const void *pixels);
extern void (GL_APIENTRY *glTexParameterf)(GLenum target, GLenum pname, GLfloat param);
extern void (GL_APIENTRY *glTexSubImage2D)(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, const void *pixels);
extern void (GL_APIENTRY *glVertexPointer)(GLint size, GLenum type, GLsizei stride, const void *pointer);
extern void (GL_APIENTRY *glViewport)(GLint x, GLint y, GLsizei width, GLsizei height);
extern void (GL_APIENTRY *glWeightPointerOES)(GLint size, GLenum type, GLsizei stride, const void *pointer);

// Fills in the pointers from the current context's driver (on Windows, SDL_GL_GetProcAddress). A function is looked
// up by its ES name first, then by its desktop names. The matrix palette is missing from most desktop drivers: its two
// array functions then do nothing (only the 3D world's skinned meshes use them). Returns false, and logs the names,
// if anything else is missing.
bool Load(void *(*getProcAddress)(const char *name));

}
