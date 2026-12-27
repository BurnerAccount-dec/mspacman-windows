// A stand-in OpenGL driver for the checks: every call the renderer makes is written to a log, one line each (integers
// in hexadecimal, floats as their bits, client pointers as "ptr", buffer offsets as "+offset"), and RunGLScenario runs
// a list of renderer operations against it. The logs are compared with the game's own calls for the same operations.
#include "GLRecorder.h"
#include "NamcoWorks/Modules/RendererOpenGL11/DefaultRendererOpenGL11.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorks/System/Configuration/DeviceProfile.h"
#include "Platform/GLES11.h"
#include <string>
#include <sstream>
#include <vector>
#include <map>
#include <cstring>
#include <cstdio>
#include <cstdarg>
#include <new>
#include <cstdlib>

using namespace NamcoWorks::System;
using namespace NamcoWorks::System::Rendering;
using namespace NamcoWorks::Modules::RendererOpenGL11;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::nwRectT;

static std::string g_log;
static unsigned g_names = 1;
static GLenum g_status = 0x8cd5, g_error = 0;

static void Out(const std::string &s) { g_log += s; g_log += '\n'; }
static std::string H(unsigned v) { char b[32]; snprintf(b, 32, "%x", v); return b; }
static std::string HL(unsigned long long v) { char b[32]; snprintf(b, 32, "%llx", v); return b; }
static std::string FB(float f) { unsigned u; memcpy(&u, &f, 4); char b[16]; snprintf(b, 16, "%08x", u); return b; }
static std::string P(const void *p)
{
    unsigned long long v = (unsigned long long)p;
    if (v == 0) return "null";
    if (v < 0x100000) return "+" + HL(v);
    return "ptr";
}
static std::string M(const float *m) { std::string s; for (int i = 0; i < 16; i++) { if (i) s += " "; s += FB(m[i]); } return s; }
static std::string Gen(int n, GLuint *names) { std::string s; for (int i = 0; i < n; i++) { names[i] = g_names; s += "->" + std::to_string(g_names++); } return s; }
static std::string Del(int n, const GLuint *names) { std::string s; for (int i = 0; i < n; i++) { if (i) s += ","; s += std::to_string(names[i]); } return s; }
static std::string Get(GLenum pname, GLint *out)
{
    std::vector<int> v;
    if (pname == 0x84e2) v = {2}; else if (pname == 0x86a2) v = {1}; else if (pname == 0x86a3) v = {0x8d64};
    else if (pname == 0xcf5) v = {4}; else if (pname == 0x8842) v = {9};
    else return "unset";
    std::string s = "->";
    for (size_t i = 0; i < v.size(); i++) { out[i] = v[i]; if (i) s += ","; s += std::to_string(v[i]); }
    return s;
}
static std::string Idx(int n, const void *p)
{
    if (p == nullptr) return "null";
    const unsigned short *u = (const unsigned short *)p; std::string s;
    for (int i = 0; i < n; i++) { if (i) s += ","; s += std::to_string(u[i]); }
    return s;
}

static void GL_APIENTRY R_glActiveTexture(GLenum a0)
{
    std::string s = "glActiveTexture(";
    s += H((unsigned)a0);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glAlphaFunc(GLenum a0, GLclampf a1)
{
    std::string s = "glAlphaFunc(";
    s += H((unsigned)a0);
    s += " "; s += FB(a1);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glBindBuffer(GLenum a0, GLuint a1)
{
    std::string s = "glBindBuffer(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glBindFramebufferOES(GLenum a0, GLuint a1)
{
    std::string s = "glBindFramebufferOES(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glBindRenderbufferOES(GLenum a0, GLuint a1)
{
    std::string s = "glBindRenderbufferOES(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glBindTexture(GLenum a0, GLuint a1)
{
    std::string s = "glBindTexture(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glBlendFunc(GLenum a0, GLenum a1)
{
    std::string s = "glBlendFunc(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glBufferData(GLenum a0, GLsizeiptr a1, const void * a2, GLenum a3)
{
    std::string s = "glBufferData(";
    s += H((unsigned)a0);
    s += " "; s += HL((unsigned long long)a1);
    s += " "; s += P(a2);
    s += " "; s += H((unsigned)a3);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glBufferSubData(GLenum a0, GLintptr a1, GLsizeiptr a2, const void * a3)
{
    std::string s = "glBufferSubData(";
    s += H((unsigned)a0);
    s += " "; s += HL((unsigned long long)a1);
    s += " "; s += HL((unsigned long long)a2);
    s += " "; s += P(a3);
    s += ")";
    Out(s);
}

static GLenum GL_APIENTRY R_glCheckFramebufferStatusOES(GLenum a0)
{
    std::string s = "glCheckFramebufferStatusOES(";
    s += H((unsigned)a0);
    s += ")";
    Out(s);
    return g_status;
}

static void GL_APIENTRY R_glClear(GLbitfield a0)
{
    std::string s = "glClear(";
    s += H((unsigned)a0);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glClearColor(GLclampf a0, GLclampf a1, GLclampf a2, GLclampf a3)
{
    std::string s = "glClearColor(";
    s += FB(a0);
    s += " "; s += FB(a1);
    s += " "; s += FB(a2);
    s += " "; s += FB(a3);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glClearStencil(GLint a0)
{
    std::string s = "glClearStencil(";
    s += H((unsigned)a0);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glClientActiveTexture(GLenum a0)
{
    std::string s = "glClientActiveTexture(";
    s += H((unsigned)a0);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glColor4f(GLfloat a0, GLfloat a1, GLfloat a2, GLfloat a3)
{
    std::string s = "glColor4f(";
    s += FB(a0);
    s += " "; s += FB(a1);
    s += " "; s += FB(a2);
    s += " "; s += FB(a3);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glColorMask(GLboolean a0, GLboolean a1, GLboolean a2, GLboolean a3)
{
    std::string s = "glColorMask(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += " "; s += H((unsigned)a2);
    s += " "; s += H((unsigned)a3);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glColorPointer(GLint a0, GLenum a1, GLsizei a2, const void * a3)
{
    std::string s = "glColorPointer(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += " "; s += H((unsigned)a2);
    s += " "; s += P(a3);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glCompressedTexImage2D(GLenum a0, GLint a1, GLenum a2, GLsizei a3, GLsizei a4, GLint a5, GLsizei a6, const void * a7)
{
    std::string s = "glCompressedTexImage2D(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += " "; s += H((unsigned)a2);
    s += " "; s += H((unsigned)a3);
    s += " "; s += H((unsigned)a4);
    s += " "; s += H((unsigned)a5);
    s += " "; s += H((unsigned)a6);
    s += " "; s += P(a7);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glCopyTexSubImage2D(GLenum a0, GLint a1, GLint a2, GLint a3, GLint a4, GLint a5, GLsizei a6, GLsizei a7)
{
    std::string s = "glCopyTexSubImage2D(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += " "; s += H((unsigned)a2);
    s += " "; s += H((unsigned)a3);
    s += " "; s += H((unsigned)a4);
    s += " "; s += H((unsigned)a5);
    s += " "; s += H((unsigned)a6);
    s += " "; s += H((unsigned)a7);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glCullFace(GLenum a0)
{
    std::string s = "glCullFace(";
    s += H((unsigned)a0);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glDeleteBuffers(GLsizei a0, const GLuint * a1)
{
    std::string s = "glDeleteBuffers(";
    s += H((unsigned)a0);
    s += " "; s += Del(a0, a1);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glDeleteFramebuffersOES(GLsizei a0, const GLuint * a1)
{
    std::string s = "glDeleteFramebuffersOES(";
    s += H((unsigned)a0);
    s += " "; s += Del(a0, a1);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glDeleteRenderbuffersOES(GLsizei a0, const GLuint * a1)
{
    std::string s = "glDeleteRenderbuffersOES(";
    s += H((unsigned)a0);
    s += " "; s += Del(a0, a1);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glDeleteTextures(GLsizei a0, const GLuint * a1)
{
    std::string s = "glDeleteTextures(";
    s += H((unsigned)a0);
    s += " "; s += Del(a0, a1);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glDepthFunc(GLenum a0)
{
    std::string s = "glDepthFunc(";
    s += H((unsigned)a0);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glDepthMask(GLboolean a0)
{
    std::string s = "glDepthMask(";
    s += H((unsigned)a0);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glDisable(GLenum a0)
{
    std::string s = "glDisable(";
    s += H((unsigned)a0);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glDisableClientState(GLenum a0)
{
    std::string s = "glDisableClientState(";
    s += H((unsigned)a0);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glDrawElements(GLenum a0, GLsizei a1, GLenum a2, const void * a3)
{
    std::string s = "glDrawElements(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += " "; s += H((unsigned)a2);
    s += " "; s += Idx(a1, a3);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glEnable(GLenum a0)
{
    std::string s = "glEnable(";
    s += H((unsigned)a0);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glEnableClientState(GLenum a0)
{
    std::string s = "glEnableClientState(";
    s += H((unsigned)a0);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glFramebufferTexture2DOES(GLenum a0, GLenum a1, GLenum a2, GLuint a3, GLint a4)
{
    std::string s = "glFramebufferTexture2DOES(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += " "; s += H((unsigned)a2);
    s += " "; s += H((unsigned)a3);
    s += " "; s += H((unsigned)a4);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glGenBuffers(GLsizei a0, GLuint * a1)
{
    std::string s = "glGenBuffers(";
    s += H((unsigned)a0);
    s += " "; s += Gen(a0, a1);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glGenFramebuffersOES(GLsizei a0, GLuint * a1)
{
    std::string s = "glGenFramebuffersOES(";
    s += H((unsigned)a0);
    s += " "; s += Gen(a0, a1);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glGenTextures(GLsizei a0, GLuint * a1)
{
    std::string s = "glGenTextures(";
    s += H((unsigned)a0);
    s += " "; s += Gen(a0, a1);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glGenerateMipmapOES(GLenum a0)
{
    std::string s = "glGenerateMipmapOES(";
    s += H((unsigned)a0);
    s += ")";
    Out(s);
}

static GLenum GL_APIENTRY R_glGetError()
{
    std::string s = "glGetError(";
    s += ")";
    Out(s);
    return g_error;
}

static void GL_APIENTRY R_glGetIntegerv(GLenum a0, GLint * a1)
{
    std::string s = "glGetIntegerv(";
    s += H((unsigned)a0);
    s += " "; s += Get(a0, a1);
    s += ")";
    Out(s);
}

static const GLubyte * GL_APIENTRY R_glGetString(GLenum a0)
{
    std::string s = "glGetString(";
    s += H((unsigned)a0);
    s += ")";
    Out(s);
    return (const GLubyte *)(a0 == GL_VERSION ? "OpenGL ES-CM 1.1" : a0 == GL_EXTENSIONS ? "GL_OES_framebuffer_object GL_OES_matrix_palette GL_OES_Extended_Matrix_Palette" : nullptr);
}

static void GL_APIENTRY R_glHint(GLenum a0, GLenum a1)
{
    std::string s = "glHint(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glLineWidth(GLfloat a0)
{
    std::string s = "glLineWidth(";
    s += FB(a0);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glLoadIdentity()
{
    std::string s = "glLoadIdentity(";
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glLoadMatrixf(const GLfloat * a0)
{
    std::string s = "glLoadMatrixf(";
    s += M(a0);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glMatrixIndexPointerOES(GLint a0, GLenum a1, GLsizei a2, const void * a3)
{
    std::string s = "glMatrixIndexPointerOES(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += " "; s += H((unsigned)a2);
    s += " "; s += P(a3);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glMatrixMode(GLenum a0)
{
    std::string s = "glMatrixMode(";
    s += H((unsigned)a0);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glNormalPointer(GLenum a0, GLsizei a1, const void * a2)
{
    std::string s = "glNormalPointer(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += " "; s += P(a2);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glPixelStorei(GLenum a0, GLint a1)
{
    std::string s = "glPixelStorei(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glPointSize(GLfloat a0)
{
    std::string s = "glPointSize(";
    s += FB(a0);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glScissor(GLint a0, GLint a1, GLsizei a2, GLsizei a3)
{
    std::string s = "glScissor(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += " "; s += H((unsigned)a2);
    s += " "; s += H((unsigned)a3);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glStencilFunc(GLenum a0, GLint a1, GLuint a2)
{
    std::string s = "glStencilFunc(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += " "; s += H((unsigned)a2);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glStencilMask(GLuint a0)
{
    std::string s = "glStencilMask(";
    s += H((unsigned)a0);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glStencilOp(GLenum a0, GLenum a1, GLenum a2)
{
    std::string s = "glStencilOp(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += " "; s += H((unsigned)a2);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glTexCoordPointer(GLint a0, GLenum a1, GLsizei a2, const void * a3)
{
    std::string s = "glTexCoordPointer(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += " "; s += H((unsigned)a2);
    s += " "; s += P(a3);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glTexEnvf(GLenum a0, GLenum a1, GLfloat a2)
{
    std::string s = "glTexEnvf(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += " "; s += FB(a2);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glTexEnvi(GLenum a0, GLenum a1, GLint a2)
{
    std::string s = "glTexEnvi(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += " "; s += H((unsigned)a2);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glTexImage2D(GLenum a0, GLint a1, GLint a2, GLsizei a3, GLsizei a4, GLint a5, GLenum a6, GLenum a7, const void * a8)
{
    std::string s = "glTexImage2D(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += " "; s += H((unsigned)a2);
    s += " "; s += H((unsigned)a3);
    s += " "; s += H((unsigned)a4);
    s += " "; s += H((unsigned)a5);
    s += " "; s += H((unsigned)a6);
    s += " "; s += H((unsigned)a7);
    s += " "; s += P(a8);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glTexParameterf(GLenum a0, GLenum a1, GLfloat a2)
{
    std::string s = "glTexParameterf(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += " "; s += FB(a2);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glTexSubImage2D(GLenum a0, GLint a1, GLint a2, GLint a3, GLsizei a4, GLsizei a5, GLenum a6, GLenum a7, const void * a8)
{
    std::string s = "glTexSubImage2D(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += " "; s += H((unsigned)a2);
    s += " "; s += H((unsigned)a3);
    s += " "; s += H((unsigned)a4);
    s += " "; s += H((unsigned)a5);
    s += " "; s += H((unsigned)a6);
    s += " "; s += H((unsigned)a7);
    s += " "; s += P(a8);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glVertexPointer(GLint a0, GLenum a1, GLsizei a2, const void * a3)
{
    std::string s = "glVertexPointer(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += " "; s += H((unsigned)a2);
    s += " "; s += P(a3);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glViewport(GLint a0, GLint a1, GLsizei a2, GLsizei a3)
{
    std::string s = "glViewport(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += " "; s += H((unsigned)a2);
    s += " "; s += H((unsigned)a3);
    s += ")";
    Out(s);
}

static void GL_APIENTRY R_glWeightPointerOES(GLint a0, GLenum a1, GLsizei a2, const void * a3)
{
    std::string s = "glWeightPointerOES(";
    s += H((unsigned)a0);
    s += " "; s += H((unsigned)a1);
    s += " "; s += H((unsigned)a2);
    s += " "; s += P(a3);
    s += ")";
    Out(s);
}

static void *Proc(const char *name)
{
    if (!strcmp(name, "glActiveTexture")) return (void *)R_glActiveTexture;
    if (!strcmp(name, "glAlphaFunc")) return (void *)R_glAlphaFunc;
    if (!strcmp(name, "glBindBuffer")) return (void *)R_glBindBuffer;
    if (!strcmp(name, "glBindFramebufferOES")) return (void *)R_glBindFramebufferOES;
    if (!strcmp(name, "glBindRenderbufferOES")) return (void *)R_glBindRenderbufferOES;
    if (!strcmp(name, "glBindTexture")) return (void *)R_glBindTexture;
    if (!strcmp(name, "glBlendFunc")) return (void *)R_glBlendFunc;
    if (!strcmp(name, "glBufferData")) return (void *)R_glBufferData;
    if (!strcmp(name, "glBufferSubData")) return (void *)R_glBufferSubData;
    if (!strcmp(name, "glCheckFramebufferStatusOES")) return (void *)R_glCheckFramebufferStatusOES;
    if (!strcmp(name, "glClear")) return (void *)R_glClear;
    if (!strcmp(name, "glClearColor")) return (void *)R_glClearColor;
    if (!strcmp(name, "glClearStencil")) return (void *)R_glClearStencil;
    if (!strcmp(name, "glClientActiveTexture")) return (void *)R_glClientActiveTexture;
    if (!strcmp(name, "glColor4f")) return (void *)R_glColor4f;
    if (!strcmp(name, "glColorMask")) return (void *)R_glColorMask;
    if (!strcmp(name, "glColorPointer")) return (void *)R_glColorPointer;
    if (!strcmp(name, "glCompressedTexImage2D")) return (void *)R_glCompressedTexImage2D;
    if (!strcmp(name, "glCopyTexSubImage2D")) return (void *)R_glCopyTexSubImage2D;
    if (!strcmp(name, "glCullFace")) return (void *)R_glCullFace;
    if (!strcmp(name, "glDeleteBuffers")) return (void *)R_glDeleteBuffers;
    if (!strcmp(name, "glDeleteFramebuffersOES")) return (void *)R_glDeleteFramebuffersOES;
    if (!strcmp(name, "glDeleteRenderbuffersOES")) return (void *)R_glDeleteRenderbuffersOES;
    if (!strcmp(name, "glDeleteTextures")) return (void *)R_glDeleteTextures;
    if (!strcmp(name, "glDepthFunc")) return (void *)R_glDepthFunc;
    if (!strcmp(name, "glDepthMask")) return (void *)R_glDepthMask;
    if (!strcmp(name, "glDisable")) return (void *)R_glDisable;
    if (!strcmp(name, "glDisableClientState")) return (void *)R_glDisableClientState;
    if (!strcmp(name, "glDrawElements")) return (void *)R_glDrawElements;
    if (!strcmp(name, "glEnable")) return (void *)R_glEnable;
    if (!strcmp(name, "glEnableClientState")) return (void *)R_glEnableClientState;
    if (!strcmp(name, "glFramebufferTexture2DOES")) return (void *)R_glFramebufferTexture2DOES;
    if (!strcmp(name, "glGenBuffers")) return (void *)R_glGenBuffers;
    if (!strcmp(name, "glGenFramebuffersOES")) return (void *)R_glGenFramebuffersOES;
    if (!strcmp(name, "glGenTextures")) return (void *)R_glGenTextures;
    if (!strcmp(name, "glGenerateMipmapOES")) return (void *)R_glGenerateMipmapOES;
    if (!strcmp(name, "glGetError")) return (void *)R_glGetError;
    if (!strcmp(name, "glGetIntegerv")) return (void *)R_glGetIntegerv;
    if (!strcmp(name, "glGetString")) return (void *)R_glGetString;
    if (!strcmp(name, "glHint")) return (void *)R_glHint;
    if (!strcmp(name, "glLineWidth")) return (void *)R_glLineWidth;
    if (!strcmp(name, "glLoadIdentity")) return (void *)R_glLoadIdentity;
    if (!strcmp(name, "glLoadMatrixf")) return (void *)R_glLoadMatrixf;
    if (!strcmp(name, "glMatrixIndexPointerOES")) return (void *)R_glMatrixIndexPointerOES;
    if (!strcmp(name, "glMatrixMode")) return (void *)R_glMatrixMode;
    if (!strcmp(name, "glNormalPointer")) return (void *)R_glNormalPointer;
    if (!strcmp(name, "glPixelStorei")) return (void *)R_glPixelStorei;
    if (!strcmp(name, "glPointSize")) return (void *)R_glPointSize;
    if (!strcmp(name, "glScissor")) return (void *)R_glScissor;
    if (!strcmp(name, "glStencilFunc")) return (void *)R_glStencilFunc;
    if (!strcmp(name, "glStencilMask")) return (void *)R_glStencilMask;
    if (!strcmp(name, "glStencilOp")) return (void *)R_glStencilOp;
    if (!strcmp(name, "glTexCoordPointer")) return (void *)R_glTexCoordPointer;
    if (!strcmp(name, "glTexEnvf")) return (void *)R_glTexEnvf;
    if (!strcmp(name, "glTexEnvi")) return (void *)R_glTexEnvi;
    if (!strcmp(name, "glTexImage2D")) return (void *)R_glTexImage2D;
    if (!strcmp(name, "glTexParameterf")) return (void *)R_glTexParameterf;
    if (!strcmp(name, "glTexSubImage2D")) return (void *)R_glTexSubImage2D;
    if (!strcmp(name, "glVertexPointer")) return (void *)R_glVertexPointer;
    if (!strcmp(name, "glViewport")) return (void *)R_glViewport;
    if (!strcmp(name, "glWeightPointerOES")) return (void *)R_glWeightPointerOES;
    return nullptr;
}

void GLRecorderForget()
{
    g_log.clear();
}

void GLRecorderLog(const char *format)
{
    Out(std::string("LOG ") + format);
}

static DefaultRendererOpenGL11 *R;
static std::map<int, Importers::ImageData *> imgs;
static std::map<int, RenderContext *> ctxs;
static std::map<int, long long> handles;
static unsigned short idx[64];
static unsigned char vbuf[64 * 44];

static void Op(std::vector<std::string> &op)
{
    std::string n = op[0];
    auto I = [&](int k) { return atoi(op[k + 1].c_str()); };
    auto F = [&](int k) { return (float)atof(op[k + 1].c_str()); };
    auto B = [&](bool v) { Out("ret " + std::to_string((int)v)); };
    auto W = [&](int v) { Out("ret " + std::to_string(v)); };
    if (n == "start") W(R->Start());
    else if (n == "stop") W(R->Stop());
    else if (n == "begin") R->BeginFrame();
    else if (n == "end") R->EndFrame();
    else if (n == "clear0") R->Clear();
    else if (n == "cleardepth") R->ClearDepth();
    else if (n == "flush") R->FlushRasterPrimitives();
    else if (n == "clear") R->Clear(I(0), I(1), I(2));
    else if (n == "depthfunc") B(R->SetDepthFunc((DepthFunc_t)I(0)));
    else if (n == "depthwrite") B(R->SetDepthWrite(I(0) != 0));
    else if (n == "blend") B(R->SetBlendFunc((BlendFunc_t)I(0), (BlendFunc_t)I(1)));
    else if (n == "cull") B(R->SetCulling((Culling_t)I(0)));
    else if (n == "scissor") B(R->EnableScissorTest(I(0) != 0));
    else if (n == "stencil") B(R->EnableStencil(I(0) != 0));
    else if (n == "stencilfunc") B(R->SetStencilFunc((StencilFunc_t)I(0), I(1)));
    else if (n == "stencilop") B(R->SetStencilOp((StencilOp_t)I(0), (StencilOp_t)I(1), (StencilOp_t)I(2)));
    else if (n == "matrixmode") B(R->SetMatrixMode((MatrixMode_t)I(0)));
    else if (n == "attrib") B(R->EnableVertexAttribArray((VertexAttribArray_t)I(0), I(1) != 0, I(2) != 0));
    else if (n == "scissorrect") R->SetScissorRect(I(0), I(1), I(2), I(3));
    else if (n == "palette") B(R->EnableMatrixPalette(I(0) != 0));
    else if (n == "maxpalette") W(R->GetMaxPaletteMatrices());
    else if (n == "etc1") B(R->IsETC1Supported());
    else if (n == "pointsize") { float f = F(0); R->SetPointSize(f); }
    else if (n == "alpharef") { float f = F(0); B(R->SetAlphaRef(f)); }
    else if (n == "combiner") { unsigned u = I(0); R->SetTextureCombiner(u, (TextureCombiners_t)I(1)); }
    else if (n == "colormask") R->SetColorMask(I(0) != 0, I(1) != 0, I(2) != 0, I(3) != 0);
    else if (n == "wrapping") R->SetTextureWrapping((TextureWrapping_t)I(0));
    else if (n == "filtering") R->SetTextureFiltering((TextureFiltering_t)I(0));
    else if (n == "viewport") { nwRectT<int> r; r.left = I(0); r.top = I(1); r.right = I(2); r.bottom = I(3); R->SetViewport(r); }
    else if (n == "scale") R->SetRasterScale(F(0), F(1));
    else if (n == "projection" || n == "transform" || n == "texmatrix") {
        int first = n == "texmatrix" ? 1 : 0;
        NamcoWorksApi::Math::Transform t;
        for (int i = 0; i < 16; i++) t.m[i] = F(first + i);
        t.m_bIdentity = false;
        if (n == "texmatrix") { int unit = I(0); B(R->SetTextureMatrix(unit, t)); }
        else if (n == "projection") R->SetProjectionMatrix(t);
        else R->SetTransform(t);
    }
    else if (n == "color") R->SetColor(I(0), I(1), I(2), I(3));
    else if (n == "drawline") { NamcoWorksApi::Math::Vector3 a, b; a.x = F(0); a.y = F(1); a.z = F(2); b.x = F(3); b.y = F(4); b.z = F(5); R->DrawLine(a, b); }
    else if (n == "daemon") { String s(op[1].c_str()); B(R->DaemonRunCommand(s)); }
    else if (n == "supports") B(R->m_pDefaultContext->SupportsFeature((char *)op[1].c_str()));
    else if (n == "img") {
        Importers::ImageData *i = new Importers::ImageData();
        int w = I(1), h = I(2);
        i->m_iWidth.m_iValue = w; i->m_iHeight.m_iValue = h; i->m_bAutoMipmaps.m_iValue = I(3);
        i->m_nMagFiltering.m_iValue = I(4); i->m_nMinFiltering.m_iValue = I(5); i->m_FileDescriptor.m_eStorage = I(6);
        i->m_iInternalFormat.m_iValue = 0x1908; i->m_iTextureFormat.m_iValue = 0x1401; i->m_nUnpackAlignment = 1;
        i->m_pPixels = new unsigned char[w * h * 4]();
        imgs[I(0)] = i;
    }
    else if (n == "compressed") { Importers::ImageData *i = imgs[I(0)]; i->m_bCompressed.m_iValue = 1; i->m_iInternalFormat.m_iValue = 0x8d64; i->m_iDataSize.m_iValue = 128; }
    else if (n == "mips") { Importers::ImageData *i = imgs[I(0)]; for (int j = 0; j < I(1); j++) i->m_Mipmaps.Add(j == 1 ? nullptr : new unsigned char[64]()); }
    else if (n == "nopixels") { delete[] imgs[I(0)]->m_pPixels; imgs[I(0)]->m_pPixels = nullptr; }
    else if (n == "changed") imgs[I(0)]->m_bChanged = true;
    else if (n == "error") g_error = I(0);
    else if (n == "status") g_status = I(0);
    else if (n == "tex") { int unit = I(0); R->SetTexture(unit, I(1) < 0 ? nullptr : imgs[I(1)]); }
    else if (n == "createtex") W((int)R->CreateTexture(imgs[I(0)]));
    else if (n == "destroytex") R->DestroyTexture(imgs[I(0)]);
    else if (n == "updatetex") R->UpdateTexture(imgs[I(0)], I(1) != 0);
    else if (n == "removeupdate") R->RemoveUpdateTexture(imgs[I(0)]);
    else if (n == "copypix") {
        Importers::ImageData *i = imgs.count(I(4)) ? imgs[I(4)] : nullptr;
        R->CopyPixelsToTexture(I(0), I(1), I(2), I(3), i);
        if (i) imgs[I(4)] = i;
    }
    else if (n == "verts") { int c = I(1); R->SetVertexData(0, vbuf, I(0), c); }
    else if (n == "draw") R->DrawPrimitives((PrimitiveType_t)I(0), I(1), idx);
    else if (n == "rendermode") R->SetRenderMode((RenderMode_t)I(0));
    else if (n == "compile") R->CompileVertexData(handles[I(0)], I(1) != 0);
    else if (n == "bind") R->BindCompiledVertexData(handles[I(0)]);
    else if (n == "delete") R->DeleteCompiledVertexData(handles[I(0)]);
    else if (n == "drawtexi") R->DrawTexi(I(0), I(1), I(2), I(3), I(4), I(5), I(6), I(7), I(8), I(9));
    else if (n == "fillrect") R->FillRect(I(0), I(1), I(2), I(3));
    else if (n == "compat") { int w = I(0), h = I(1); RenderContext *c = R->m_pCurrentContext->CreateCompatibleContext(w, h); ctxs[I(2)] = c; Out(c ? "ret ctx" : "ret null"); }
    else if (n == "compatimg") { RenderContext *c = R->m_pCurrentContext->CreateCompatibleContext(imgs[I(0)]); ctxs[I(1)] = c; Out(c ? "ret ctx" : "ret null"); }
    else if (n == "setctx") R->SetCurrentRenderContext(I(0) < 0 ? nullptr : ctxs[I(0)]);
    else if (n == "delctx") { delete ctxs[I(0)]; ctxs.erase(I(0)); }
    else { Out("UNKNOWN " + n); }
}

std::string RunGLScenario(const char *text)
{
    static bool registered;
    if (!registered) {
        for (int i = 0; i < 64; i++) idx[i] = (unsigned short)i;
        for (int i = 0; i < 64 * 44; i++) vbuf[i] = (unsigned char)((i * 7) & 0xff);
        registered = true;
    }
    g_log.clear(); g_names = 1; g_status = 0x8cd5; g_error = 0;
    imgs.clear(); ctxs.clear(); handles.clear();
    GLES11::Load(Proc);
    Configuration::DeviceProfile::m_nScreenWidth = 480;
    Configuration::DeviceProfile::m_nScreenHeight = 320;
    void *mem = malloc(sizeof(DefaultRendererOpenGL11)); memset(mem, 0xab, sizeof(DefaultRendererOpenGL11));
    R = new (mem) DefaultRendererOpenGL11();
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream words(line);
        std::vector<std::string> op; std::string w;
        while (words >> w) op.push_back(w);
        if (op.empty()) continue;
        Out("# " + line);
        Op(op);
    }
    for (auto &context : ctxs)
        delete context.second;
    for (auto &image : imgs)
        delete image.second;
    R->~DefaultRendererOpenGL11();
    free(mem);
    return g_log;
}
