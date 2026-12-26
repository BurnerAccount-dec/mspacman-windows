#include "Platform/GLES11.h"
#include "Platform/Log.h"

namespace GLES11 {

void (GL_APIENTRY *glActiveTexture)(GLenum texture);
void (GL_APIENTRY *glAlphaFunc)(GLenum func, GLclampf ref);
void (GL_APIENTRY *glBindBuffer)(GLenum target, GLuint buffer);
void (GL_APIENTRY *glBindFramebufferOES)(GLenum target, GLuint framebuffer);
void (GL_APIENTRY *glBindRenderbufferOES)(GLenum target, GLuint renderbuffer);
void (GL_APIENTRY *glBindTexture)(GLenum target, GLuint texture);
void (GL_APIENTRY *glBlendFunc)(GLenum sfactor, GLenum dfactor);
void (GL_APIENTRY *glBufferData)(GLenum target, GLsizeiptr size, const void *data, GLenum usage);
void (GL_APIENTRY *glBufferSubData)(GLenum target, GLintptr offset, GLsizeiptr size, const void *data);
GLenum (GL_APIENTRY *glCheckFramebufferStatusOES)(GLenum target);
void (GL_APIENTRY *glClear)(GLbitfield mask);
void (GL_APIENTRY *glClearColor)(GLclampf red, GLclampf green, GLclampf blue, GLclampf alpha);
void (GL_APIENTRY *glClearStencil)(GLint s);
void (GL_APIENTRY *glClientActiveTexture)(GLenum texture);
void (GL_APIENTRY *glColor4f)(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha);
void (GL_APIENTRY *glColorMask)(GLboolean red, GLboolean green, GLboolean blue, GLboolean alpha);
void (GL_APIENTRY *glColorPointer)(GLint size, GLenum type, GLsizei stride, const void *pointer);
void (GL_APIENTRY *glCompressedTexImage2D)(GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height, GLint border, GLsizei imageSize, const void *data);
void (GL_APIENTRY *glCopyTexSubImage2D)(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint x, GLint y, GLsizei width, GLsizei height);
void (GL_APIENTRY *glCullFace)(GLenum mode);
void (GL_APIENTRY *glDeleteBuffers)(GLsizei n, const GLuint *buffers);
void (GL_APIENTRY *glDeleteFramebuffersOES)(GLsizei n, const GLuint *framebuffers);
void (GL_APIENTRY *glDeleteRenderbuffersOES)(GLsizei n, const GLuint *renderbuffers);
void (GL_APIENTRY *glDeleteTextures)(GLsizei n, const GLuint *textures);
void (GL_APIENTRY *glDepthFunc)(GLenum func);
void (GL_APIENTRY *glDepthMask)(GLboolean flag);
void (GL_APIENTRY *glDisable)(GLenum cap);
void (GL_APIENTRY *glDisableClientState)(GLenum array);
void (GL_APIENTRY *glDrawElements)(GLenum mode, GLsizei count, GLenum type, const void *indices);
void (GL_APIENTRY *glEnable)(GLenum cap);
void (GL_APIENTRY *glEnableClientState)(GLenum array);
void (GL_APIENTRY *glFramebufferTexture2DOES)(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level);
void (GL_APIENTRY *glGenBuffers)(GLsizei n, GLuint *buffers);
void (GL_APIENTRY *glGenFramebuffersOES)(GLsizei n, GLuint *framebuffers);
void (GL_APIENTRY *glGenTextures)(GLsizei n, GLuint *textures);
void (GL_APIENTRY *glGenerateMipmapOES)(GLenum target);
GLenum (GL_APIENTRY *glGetError)();
void (GL_APIENTRY *glGetIntegerv)(GLenum pname, GLint *params);
const GLubyte *(GL_APIENTRY *glGetString)(GLenum name);
void (GL_APIENTRY *glHint)(GLenum target, GLenum mode);
void (GL_APIENTRY *glLineWidth)(GLfloat width);
void (GL_APIENTRY *glLoadIdentity)();
void (GL_APIENTRY *glLoadMatrixf)(const GLfloat *m);
void (GL_APIENTRY *glMatrixIndexPointerOES)(GLint size, GLenum type, GLsizei stride, const void *pointer);
void (GL_APIENTRY *glMatrixMode)(GLenum mode);
void (GL_APIENTRY *glNormalPointer)(GLenum type, GLsizei stride, const void *pointer);
void (GL_APIENTRY *glPixelStorei)(GLenum pname, GLint param);
void (GL_APIENTRY *glPointSize)(GLfloat size);
void (GL_APIENTRY *glScissor)(GLint x, GLint y, GLsizei width, GLsizei height);
void (GL_APIENTRY *glStencilFunc)(GLenum func, GLint ref, GLuint mask);
void (GL_APIENTRY *glStencilMask)(GLuint mask);
void (GL_APIENTRY *glStencilOp)(GLenum fail, GLenum zfail, GLenum zpass);
void (GL_APIENTRY *glTexCoordPointer)(GLint size, GLenum type, GLsizei stride, const void *pointer);
void (GL_APIENTRY *glTexEnvf)(GLenum target, GLenum pname, GLfloat param);
void (GL_APIENTRY *glTexEnvi)(GLenum target, GLenum pname, GLint param);
void (GL_APIENTRY *glTexImage2D)(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const void *pixels);
void (GL_APIENTRY *glTexParameterf)(GLenum target, GLenum pname, GLfloat param);
void (GL_APIENTRY *glTexSubImage2D)(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, const void *pixels);
void (GL_APIENTRY *glVertexPointer)(GLint size, GLenum type, GLsizei stride, const void *pointer);
void (GL_APIENTRY *glViewport)(GLint x, GLint y, GLsizei width, GLsizei height);
void (GL_APIENTRY *glWeightPointerOES)(GLint size, GLenum type, GLsizei stride, const void *pointer);

// used when the driver has no matrix palette
static void GL_APIENTRY NoArrayPointer(GLint, GLenum, GLsizei, const void *)
{
}

struct Entry {
    void **pointer;
    const char *names[3];
};

// The desktop names come first: some drivers also give functions for the mobile (OES) ones, which do nothing here.
bool Load(void *(*getProcAddress)(const char *name))
{
    Entry entries[] = {
        { (void **)&glActiveTexture, { "glActiveTexture", "glActiveTextureARB" } },
        { (void **)&glAlphaFunc, { "glAlphaFunc" } },
        { (void **)&glBindBuffer, { "glBindBuffer", "glBindBufferARB" } },
        { (void **)&glBindFramebufferOES, { "glBindFramebuffer", "glBindFramebufferEXT", "glBindFramebufferOES" } },
        { (void **)&glBindRenderbufferOES, { "glBindRenderbuffer", "glBindRenderbufferEXT", "glBindRenderbufferOES" } },
        { (void **)&glBindTexture, { "glBindTexture" } },
        { (void **)&glBlendFunc, { "glBlendFunc" } },
        { (void **)&glBufferData, { "glBufferData", "glBufferDataARB" } },
        { (void **)&glBufferSubData, { "glBufferSubData", "glBufferSubDataARB" } },
        { (void **)&glCheckFramebufferStatusOES, { "glCheckFramebufferStatus", "glCheckFramebufferStatusEXT", "glCheckFramebufferStatusOES" } },
        { (void **)&glClear, { "glClear" } },
        { (void **)&glClearColor, { "glClearColor" } },
        { (void **)&glClearStencil, { "glClearStencil" } },
        { (void **)&glClientActiveTexture, { "glClientActiveTexture", "glClientActiveTextureARB" } },
        { (void **)&glColor4f, { "glColor4f" } },
        { (void **)&glColorMask, { "glColorMask" } },
        { (void **)&glColorPointer, { "glColorPointer" } },
        { (void **)&glCompressedTexImage2D, { "glCompressedTexImage2D", "glCompressedTexImage2DARB" } },
        { (void **)&glCopyTexSubImage2D, { "glCopyTexSubImage2D" } },
        { (void **)&glCullFace, { "glCullFace" } },
        { (void **)&glDeleteBuffers, { "glDeleteBuffers", "glDeleteBuffersARB" } },
        { (void **)&glDeleteFramebuffersOES, { "glDeleteFramebuffers", "glDeleteFramebuffersEXT", "glDeleteFramebuffersOES" } },
        { (void **)&glDeleteRenderbuffersOES, { "glDeleteRenderbuffers", "glDeleteRenderbuffersEXT", "glDeleteRenderbuffersOES" } },
        { (void **)&glDeleteTextures, { "glDeleteTextures" } },
        { (void **)&glDepthFunc, { "glDepthFunc" } },
        { (void **)&glDepthMask, { "glDepthMask" } },
        { (void **)&glDisable, { "glDisable" } },
        { (void **)&glDisableClientState, { "glDisableClientState" } },
        { (void **)&glDrawElements, { "glDrawElements" } },
        { (void **)&glEnable, { "glEnable" } },
        { (void **)&glEnableClientState, { "glEnableClientState" } },
        { (void **)&glFramebufferTexture2DOES, { "glFramebufferTexture2D", "glFramebufferTexture2DEXT", "glFramebufferTexture2DOES" } },
        { (void **)&glGenBuffers, { "glGenBuffers", "glGenBuffersARB" } },
        { (void **)&glGenFramebuffersOES, { "glGenFramebuffers", "glGenFramebuffersEXT", "glGenFramebuffersOES" } },
        { (void **)&glGenTextures, { "glGenTextures" } },
        { (void **)&glGenerateMipmapOES, { "glGenerateMipmap", "glGenerateMipmapEXT", "glGenerateMipmapOES" } },
        { (void **)&glGetError, { "glGetError" } },
        { (void **)&glGetIntegerv, { "glGetIntegerv" } },
        { (void **)&glGetString, { "glGetString" } },
        { (void **)&glHint, { "glHint" } },
        { (void **)&glLineWidth, { "glLineWidth" } },
        { (void **)&glLoadIdentity, { "glLoadIdentity" } },
        { (void **)&glLoadMatrixf, { "glLoadMatrixf" } },
        { (void **)&glMatrixIndexPointerOES, { "glMatrixIndexPointerARB", "glMatrixIndexPointerOES" } },
        { (void **)&glMatrixMode, { "glMatrixMode" } },
        { (void **)&glNormalPointer, { "glNormalPointer" } },
        { (void **)&glPixelStorei, { "glPixelStorei" } },
        { (void **)&glPointSize, { "glPointSize" } },
        { (void **)&glScissor, { "glScissor" } },
        { (void **)&glStencilFunc, { "glStencilFunc" } },
        { (void **)&glStencilMask, { "glStencilMask" } },
        { (void **)&glStencilOp, { "glStencilOp" } },
        { (void **)&glTexCoordPointer, { "glTexCoordPointer" } },
        { (void **)&glTexEnvf, { "glTexEnvf" } },
        { (void **)&glTexEnvi, { "glTexEnvi" } },
        { (void **)&glTexImage2D, { "glTexImage2D" } },
        { (void **)&glTexParameterf, { "glTexParameterf" } },
        { (void **)&glTexSubImage2D, { "glTexSubImage2D" } },
        { (void **)&glVertexPointer, { "glVertexPointer" } },
        { (void **)&glViewport, { "glViewport" } },
        { (void **)&glWeightPointerOES, { "glWeightPointerARB", "glWeightPointerOES" } },
    };
    bool loaded = true;
    for (Entry &entry : entries) {
        *entry.pointer = nullptr;
        for (int i = 0; i < 3 && *entry.pointer == nullptr && entry.names[i] != nullptr; i++)
            *entry.pointer = getProcAddress(entry.names[i]);
        if (*entry.pointer != nullptr)
            continue;
        if (entry.pointer == (void **)&glMatrixIndexPointerOES)
            glMatrixIndexPointerOES = NoArrayPointer;
        else if (entry.pointer == (void **)&glWeightPointerOES)
            glWeightPointerOES = NoArrayPointer;
        else {
            _nwKrnOutPrintfI("OpenGL: %s is missing", entry.names[0]);
            loaded = false;
        }
    }
    return loaded;
}

}
