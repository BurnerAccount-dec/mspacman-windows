#include "NamcoWorks/Modules/RendererOpenGL11/DefaultRendererOpenGL11.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorks/System/Configuration/DeviceProfile.h"
#include "Platform/GLES11.h"
#include "Platform/Log.h"
#include <climits>
#include <cmath>

namespace NamcoWorks { namespace Modules { namespace RendererOpenGL11 {

using namespace GLES11;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::nwRectT;
using NamcoWorksApi::Math::Matrix;
using NamcoWorksApi::Math::Transform;
using NamcoWorksApi::Math::Vector3;
using System::Importers::ImageData;
using System::Rendering::Renderer;
using System::Rendering::RenderContext;
using System::Rendering::VertexFormat;
using namespace System::Rendering;

unsigned int stencil_ops[6] = { GL_KEEP, GL_ZERO, GL_REPLACE, GL_INCR, GL_DECR, GL_INVERT };
unsigned int stencil_funcs[8] = { 0, 0, GL_LESS, GL_LEQUAL, GL_EQUAL, GL_GREATER, GL_GEQUAL, GL_ALWAYS };
unsigned int VERTEX_ARRAYS_GL[15] = {
    GL_VERTEX_ARRAY, GL_NORMAL_ARRAY, GL_COLOR_ARRAY,
    GL_TEXTURE_COORD_ARRAY, GL_TEXTURE_COORD_ARRAY, GL_TEXTURE_COORD_ARRAY, GL_TEXTURE_COORD_ARRAY,
    GL_TEXTURE_COORD_ARRAY, GL_TEXTURE_COORD_ARRAY, GL_TEXTURE_COORD_ARRAY, GL_TEXTURE_COORD_ARRAY,
    GL_WEIGHT_ARRAY_OES, GL_MATRIX_INDEX_ARRAY_OES, 0, 0
};
unsigned int MATRIX_MODES_GL[35] = {
    GL_MODELVIEW, GL_PROJECTION, GL_TEXTURE,
    GL_MATRIX_PALETTE_OES, GL_MATRIX_PALETTE_OES, GL_MATRIX_PALETTE_OES, GL_MATRIX_PALETTE_OES,
    GL_MATRIX_PALETTE_OES, GL_MATRIX_PALETTE_OES, GL_MATRIX_PALETTE_OES, GL_MATRIX_PALETTE_OES,
    GL_MATRIX_PALETTE_OES, GL_MATRIX_PALETTE_OES, GL_MATRIX_PALETTE_OES, GL_MATRIX_PALETTE_OES,
    GL_MATRIX_PALETTE_OES, GL_MATRIX_PALETTE_OES, GL_MATRIX_PALETTE_OES, GL_MATRIX_PALETTE_OES,
    GL_MATRIX_PALETTE_OES, GL_MATRIX_PALETTE_OES, GL_MATRIX_PALETTE_OES, GL_MATRIX_PALETTE_OES,
    GL_MATRIX_PALETTE_OES, GL_MATRIX_PALETTE_OES, GL_MATRIX_PALETTE_OES, GL_MATRIX_PALETTE_OES,
    GL_MATRIX_PALETTE_OES, GL_MATRIX_PALETTE_OES, GL_MATRIX_PALETTE_OES, GL_MATRIX_PALETTE_OES,
    GL_MATRIX_PALETTE_OES, GL_MATRIX_PALETTE_OES, GL_MATRIX_PALETTE_OES, GL_MATRIX_PALETTE_OES
};
unsigned int PRIMITIVE_TYPES_GL[5] = { GL_TRIANGLES, GL_LINES, GL_LINE_STRIP, GL_TRIANGLE_STRIP, GL_POINTS };
unsigned int ELEM_TYPES_GL[3] = { GL_FLOAT, GL_SHORT, GL_UNSIGNED_BYTE };
unsigned int RENDERER_MAIN_RENDERBUFFER;
unsigned int RENDERER_MAIN_FRAMEBUFFER;

// The arm64 float-to-int conversion the game uses: saturating, NaN gives 0
static int ToInt(float value)
{
    if (value != value)
        return 0;
    if (value >= 2147483648.0f)
        return INT_MAX;
    if (value <= -2147483648.0f)
        return INT_MIN;
    return (int)value;
}

// 0x2cd7f4: the smallest power of 2 not below the value (1 for 0 and below)
int NEXT_POW2(const int &value)
{
    int pow2 = 1;
    while (pow2 < value)
        pow2 = pow2 << 1;
    return pow2;
}

// 0x30dbdc: empty in the game
void InitPrototypes(RenderContext *)
{
}

// ---------------------------------------------------------------------------------------------------------------------
// RenderContextOGLES11Android

System::Reflection::ClassDesc *RenderContextOGLES11Android::CD;

// 0x45d92c
RenderContextOGLES11Android::RenderContextOGLES11Android()
{
}

// 0x45dacc
RenderContextOGLES11Android::RenderContextOGLES11Android(Renderer *renderer, bool offscreen, nwRectT<int> &presentRect)
    : RenderContext(renderer, offscreen, presentRect)
{
    m_pUnknown78 = nullptr;
}

// 0x3659f8: then the base destructor runs RenderContext::Destroy
RenderContextOGLES11Android::~RenderContextOGLES11Android()
{
    RenderContextOGLES11Android::Destroy();
}

// 0x45d9e0
void *RenderContextOGLES11Android::InstantiateClass()
{
    return new RenderContextOGLES11Android();
}

// 0x2b8c64
System::Reflection::ClassDesc *RenderContextOGLES11Android::GetCD()
{
    return CD;
}

// 0x460acc
bool RenderContextOGLES11Android::IsKindOf(char *name)
{
    return IsKindOf(System::Reflection::ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x457f80
bool RenderContextOGLES11Android::IsKindOf(System::Reflection::ClassDesc *desc)
{
    return System::Reflection::ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x42a56c
String RenderContextOGLES11Android::GetDescription()
{
    return String("Standard OpenGL ES 1.1 Android Render Context");
}

// 0x318418: the surface itself is made by the platform; the context takes the screen's size, the format and the
// main framebuffer's names
bool RenderContextOGLES11Android::CreateContext(Renderer *renderer, void *, FrameBufferFormat_t &format, void *)
{
    m_pRenderer = renderer;
    int left = 0;
    int top = 0;
    int width = System::Configuration::DeviceProfile::m_nScreenWidth;
    int height = System::Configuration::DeviceProfile::m_nScreenHeight;
    m_PresentRect = nwRectT<int>(left, top, width, height);
    m_Format = format;
    unsigned int *names = new unsigned int[2];
    names[0] = 0;
    names[0] = RENDERER_MAIN_FRAMEBUFFER;
    names[1] = RENDERER_MAIN_RENDERBUFFER;
    m_pHandle = names;
    return true;
}

// 0x35dafc: an offscreen context drawing into a new black texture of that size
RenderContext *RenderContextOGLES11Android::CreateCompatibleContext(const int &width, const int &height)
{
    int left = 0;
    int top = 0;
    nwRectT<int> rect(left, top, width, height);
    RenderContextOGLES11Android *context = new RenderContextOGLES11Android(m_pRenderer, true, rect);
    context->AttachTexture();
    ImageData *texture = context->GetAttachedTexture(false);
    unsigned int *names = CreateFrameBuffer(texture);
    if (names == nullptr) {
        delete context;
        return nullptr;
    }
    context->SetHandle(names);
    return context;
}

// 0x35dbdc: an offscreen context drawing into the image, made a texture first
RenderContext *RenderContextOGLES11Android::CreateCompatibleContext(ImageData *image)
{
    m_pRenderer->CreateTexture(image);
    int left = 0;
    int top = 0;
    nwRectT<int> rect(left, top, image->m_nTextureWidth, image->m_nTextureHeight);
    RenderContextOGLES11Android *context = new RenderContextOGLES11Android(m_pRenderer, true, rect);
    unsigned int *names = CreateFrameBuffer(image);
    if (names == nullptr) {
        delete context;
        return nullptr;
    }
    context->SetHandle(names);
    return context;
}

// 0x2bab9c: an offscreen context deletes its framebuffer and renderbuffer. Without a handle the game deletes the
// names of the main buffers (swapped, both 0); the attached texture is left to the base destructor.
bool RenderContextOGLES11Android::Destroy()
{
    if (IsValid()) {
        if (m_bOffscreen) {
            unsigned int *names = (unsigned int *)m_pHandle;
            unsigned int name = names != nullptr ? names[0] : RENDERER_MAIN_RENDERBUFFER;
            glDeleteFramebuffersOES(1, &name);
            name = names != nullptr ? names[1] : RENDERER_MAIN_FRAMEBUFFER;
            glDeleteRenderbuffersOES(1, &name);
        }
        if (m_pHandle != nullptr) {
            delete[] (unsigned int *)m_pHandle;
            m_pHandle = nullptr;
        }
        m_pUnknown18 = nullptr;
        m_pUnknown78 = nullptr;
    }
    return false;
}

// 0x2ee658: the main context binds the main buffers; an offscreen one its framebuffer and no renderbuffer
void RenderContextOGLES11Android::SetActive()
{
    unsigned int framebuffer = RENDERER_MAIN_FRAMEBUFFER;
    unsigned int renderbuffer = RENDERER_MAIN_RENDERBUFFER;
    if (m_bOffscreen) {
        unsigned int *names = (unsigned int *)m_pHandle;
        if (names == nullptr)
            framebuffer = RENDERER_MAIN_RENDERBUFFER;
        else
            framebuffer = names[0];
        renderbuffer = 0;
    }
    _nwKrnOutPrintfI("RenderContextOGLES11Android::SetActive: fbid=%d rbid=%d", framebuffer, renderbuffer);
    glBindFramebufferOES(GL_FRAMEBUFFER_OES, framebuffer);
    glBindRenderbufferOES(GL_RENDERBUFFER_OES, renderbuffer);
}

// 0x2b8ca0
bool RenderContextOGLES11Android::IsValid()
{
    return true;
}

// 0x32a59c
String RenderContextOGLES11Android::GetVersion()
{
    const char *version;
    if (IsValid())
        version = (const char *)glGetString(GL_VERSION);
    else
        version = "not valid";
    return String(version);
}

// 0x32a5f0: the feature's name anywhere in the extension list, case ignored
bool RenderContextOGLES11Android::SupportsFeature(char *feature)
{
    bool supported = IsValid();
    if (supported) {
        String extensions((const char *)glGetString(GL_EXTENSIONS));
        extensions.ToLowerCase();
        String name(feature);
        name.ToLowerCase();
        supported = extensions.Find(name) >= 0;
    }
    return supported;
}

// 0x2b8c74: none
void *RenderContextOGLES11Android::GetFunctionPointer(char *)
{
    IsValid();
    return nullptr;
}

// 0x2b8c98: the platform swaps the buffers after the frame
bool RenderContextOGLES11Android::PresentBuffer()
{
    return true;
}

// 0x38891c
void RenderContextOGLES11Android::AttachTexture()
{
    RenderContext::AttachTexture();
}

// 0x30daf8: a framebuffer drawing into the image's texture. When it is not complete both names are deleted and
// zeroed, but the names are still returned; no renderbuffer is ever made.
unsigned int *RenderContextOGLES11Android::CreateFrameBuffer(ImageData *image)
{
    unsigned int framebuffer;
    glGenFramebuffersOES(1, &framebuffer);
    unsigned int renderbuffer = 0;
    glBindFramebufferOES(GL_FRAMEBUFFER_OES, framebuffer);
    int unit = 0;
    m_pRenderer->SetTexture(unit, nullptr);
    glFramebufferTexture2DOES(GL_FRAMEBUFFER_OES, GL_COLOR_ATTACHMENT0_OES, GL_TEXTURE_2D, *(unsigned int *)image->m_pData, 0);
    m_bOffscreenWorks = glCheckFramebufferStatusOES(GL_FRAMEBUFFER_OES) == GL_FRAMEBUFFER_COMPLETE_OES;
    if (!m_bOffscreenWorks) {
        glDeleteFramebuffersOES(1, &framebuffer);
        glDeleteRenderbuffersOES(1, &renderbuffer);
        framebuffer = 0;
        renderbuffer = 0;
    }
    _nwKrnOutPrintfI("RenderContextOGLES11Android::CreateFrameBuffer: fbid=%d rbid=%d", framebuffer, renderbuffer);
    unsigned int *names = new unsigned int[2];
    names[0] = 0;
    names[0] = framebuffer;
    names[1] = renderbuffer;
    return names;
}

// 0x30dbd8: empty in the game
void RenderContextOGLES11Android::PrintLastError()
{
}

// ---------------------------------------------------------------------------------------------------------------------
// DefaultRendererOpenGL11

System::Reflection::ClassDesc *DefaultRendererOpenGL11::CD;

// 0x50651c
DefaultRendererOpenGL11::DefaultRendererOpenGL11()
{
    m_pDefaultTexture = nullptr;
    m_nMaxTextureUnits = 0;     // left as the allocation had it by the game; read only after SetupStateVariables
}

// 0x506590
DefaultRendererOpenGL11::~DefaultRendererOpenGL11()
{
}

// 0x506564
void *DefaultRendererOpenGL11::InstantiateClass()
{
    return new DefaultRendererOpenGL11();
}

// 0x2b6d18
System::Reflection::ClassDesc *DefaultRendererOpenGL11::GetCD()
{
    return CD;
}

// 0x460a90
bool DefaultRendererOpenGL11::IsKindOf(char *name)
{
    return IsKindOf(System::Reflection::ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x458eb0
bool DefaultRendererOpenGL11::IsKindOf(System::Reflection::ClassDesc *desc)
{
    return System::Reflection::ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x42a6d8
String DefaultRendererOpenGL11::GetDescription()
{
    return String("Default Renderer GL1.1");
}

// 0x388a0c
int DefaultRendererOpenGL11::Start()
{
    CreateDefaultRenderContext();
    SetCurrentRenderContext(m_pDefaultContext);
    InitPrototypes(m_pDefaultContext);
    SetupDefaultStates();
    SetupStateVariables();
    SetupDefaultTexture();
    return 0;
}

// 0x2b9354
int DefaultRendererOpenGL11::Stop()
{
    DestroyTexture(m_pDefaultTexture);
    if (m_pDefaultTexture != nullptr) {
        delete m_pDefaultTexture;
        m_pDefaultTexture = nullptr;
    }
    if (m_pDefaultContext != nullptr) {
        delete m_pDefaultContext;
        m_pDefaultContext = nullptr;
    }
    DeleteCompiledVertexData(m_nCompiledVertexData);
    if (m_pLineVertices != nullptr) {
        delete[] m_pLineVertices;
        m_pLineVertices = nullptr;
    }
    if (m_pLineIndices != nullptr) {
        delete[] m_pLineIndices;
        m_pLineIndices = nullptr;
    }
    m_pCurrentContext = nullptr;
    return 0;
}

// 0x415634: the batch is drawn from client memory with alpha testing off
void DefaultRendererOpenGL11::FlushRasterPrimitives()
{
    if (m_RasterVertices.m_nCount != 0 && m_RasterIndices.m_nCount != 0) {
        long long none = 0;
        BindCompiledVertexData(none);
        float reference = 0.0f;
        SetAlphaRef(reference);
        Renderer::FlushRasterPrimitives();
    }
}

// 0x45d958: an old default context is deleted first
RenderContext *DefaultRendererOpenGL11::CreateDefaultRenderContext()
{
    if (m_pDefaultContext != nullptr) {
        delete m_pDefaultContext;
        m_pDefaultContext = nullptr;
    }
    m_pDefaultContext = new RenderContextOGLES11Android();
    m_pDefaultContext->CreateContext(this, nullptr, RenderContext::RGBA8D16, nullptr);
    return m_pDefaultContext;
}

// 0x2b8cd4
void DefaultRendererOpenGL11::DestroyDefaultRenderContext()
{
    if (m_pDefaultContext != nullptr) {
        delete m_pDefaultContext;
        m_pDefaultContext = nullptr;
    }
}

// 0x319244: the clip becomes the whole surface, then the modelview matrix is reset
void DefaultRendererOpenGL11::BeginFrame()
{
    if (m_pCurrentContext != nullptr && m_pCurrentContext->IsValid()) {
        m_Clip.Set(*m_pCurrentContext->GetPresentRect());
        Clear();
        SetMatrixMode((MatrixMode_t)0);
        glLoadIdentity();
    }
}

// 0x3488e0: the textures changed during the frame are made again after it
void DefaultRendererOpenGL11::EndFrame()
{
    m_pDefaultContext->PresentBuffer();
    if (m_UpdateTextures.m_nCount != 0) {
        for (long i = 0; (int)i < m_UpdateTextures.m_nCount; i++)
            UpdateTexture(m_UpdateTextures[(int)i], true);
        m_UpdateTextures.Resize(0);
    }
    Renderer::EndFrame();
}

// 0x2b8ca8
void DefaultRendererOpenGL11::Clear()
{
    Clear(0, 0, 0);
}

// 0x318b28: sets the clear colour and the viewport to the whole surface; the game never calls glClear here
void DefaultRendererOpenGL11::Clear(int red, int green, int blue)
{
    EnableScissorTest(false);
    glClearColor((float)red / 255.0f, (float)green / 255.0f, (float)blue / 255.0f, 1.0f);
    nwRectT<int> rect;
    rect.Set(*m_pCurrentContext->GetPresentRect());
    System::Configuration::DeviceProfile::TransformCoordinates(rect);
    glViewport(rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top);
}

// 0x2ba128
void DefaultRendererOpenGL11::ClearDepth()
{
    SetDepthWrite(true);
    glClear(GL_DEPTH_BUFFER_BIT);
}

// 0x30e468: makes the image's texture on unit 0 and returns its name; the unit's texture is bound again after
unsigned int DefaultRendererOpenGL11::CreateTexture(ImageData *image)
{
    ImageData *bound = m_pTextures[0];
    if (image == nullptr)
        return 0;
    if (image->m_pPixels == nullptr)
        return 0;
    if (image->m_pData != nullptr)
        DestroyTexture(image);
    if (image->m_pData == nullptr)
        image->m_pData = new unsigned char[4];   // the texture's name
    int size;
    if (image->m_nTextureWidth == 0) {
        size = image->m_iWidth;
        image->m_nTextureWidth = NEXT_POW2(size);
    }
    if (image->m_nTextureHeight == 0) {
        size = image->m_iHeight;
        image->m_nTextureHeight = NEXT_POW2(size);
    }
    size = 0;
    SetActiveTextureUnit(size);
    unsigned int *name = (unsigned int *)image->m_pData;
    glGenTextures(1, name);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, (float)GL_MODULATE);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, (float)GL_REPEAT);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, (float)GL_REPEAT);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, *name);
    bool mipmaps = 0 < image->m_bAutoMipmaps.m_iValue;
    float magFilter = (float)GL_NEAREST;
    int filtering = image->m_nMagFiltering;
    if (filtering != 0 && filtering == 1)
        magFilter = (float)GL_LINEAR;
    // The game leaves a register's old contents for a value past 5; 0 makes GL refuse it, as it would refuse those
    float minFilter = 0.0f;
    switch ((int)image->m_nMinFiltering) {
    case 0: minFilter = (float)GL_NEAREST; break;
    case 1: minFilter = (float)GL_LINEAR; break;
    case 2: minFilter = (float)GL_NEAREST_MIPMAP_NEAREST; break;
    case 3: minFilter = (float)GL_LINEAR_MIPMAP_NEAREST; break;
    case 4: minFilter = (float)GL_NEAREST_MIPMAP_LINEAR; break;
    case 5: minFilter = (float)GL_LINEAR_MIPMAP_LINEAR; break;
    }
    glTexParameterf(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, mipmaps ? 1.0f : 0.0f);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minFilter);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, magFilter);
    int width = image->m_nTextureWidth;
    int height = image->m_nTextureHeight;
    int compressed = image->m_bCompressed;
    if (compressed != 0) {
        int format = image->m_iInternalFormat;
        int dataSize = image->m_iDataSize;
        glCompressedTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, dataSize, image->m_pPixels);
        GLenum error = glGetError();
        if (error == GL_INVALID_ENUM)
            _nwKrnOutPrintfI("%s", "Gl invalid enum");
        else if (error == GL_INVALID_VALUE)
            _nwKrnOutPrintfI("%s", "Gl invalid VALUE");
        else
            _nwKrnOutPrintfI("v - %d", error);
    } else {
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &size);
        glPixelStorei(GL_UNPACK_ALIGNMENT, image->m_nUnpackAlignment);
        unsigned char *pixels = image->m_pPixels;
        if (pixels == nullptr) {
            // never reached: images without pixels returned at the top
            int internalFormat = image->m_iInternalFormat;
            int format = image->m_iInternalFormat;
            int type = image->m_iTextureFormat;
            glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, compressed, format, type, pixels);
        } else if ((int)image->m_iWidth == image->m_nTextureWidth && (int)image->m_iHeight == image->m_nTextureHeight) {
            glTexImage2D(GL_TEXTURE_2D, compressed, image->m_iInternalFormat.m_iValue, width, height, compressed,
                         image->m_iInternalFormat.m_iValue, image->m_iTextureFormat.m_iValue, pixels);
        } else {
            // a power-of-2 texture of uninitialised memory, the image in its top left corner (rows go bottom up)
            unsigned char *empty = new unsigned char[(long)(width * height * 4)];
            glTexImage2D(GL_TEXTURE_2D, 0, image->m_iInternalFormat.m_iValue, width, height, 0,
                         image->m_iInternalFormat.m_iValue, image->m_iTextureFormat.m_iValue, empty);
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, height - image->m_iHeight.m_iValue, image->m_iWidth.m_iValue,
                            image->m_iHeight.m_iValue, image->m_iInternalFormat.m_iValue,
                            image->m_iTextureFormat.m_iValue, image->m_pPixels);
            delete[] empty;
        }
        if (0 < image->m_Mipmaps.m_nCount) {
            int level = image->m_iHeight;
            for (long i = 0; (int)i < image->m_Mipmaps.m_nCount; i++) {
                level = level / 2;
                if (image->m_Mipmaps.m_Items.data()[i] != nullptr) {
                    int internalFormat = image->m_iInternalFormat;
                    int format = image->m_iInternalFormat;
                    int type = image->m_iTextureFormat;
                    glTexImage2D(GL_TEXTURE_2D, (int)i + 1, internalFormat, level, level, 0, format, type,
                                 image->m_Mipmaps.m_Items.data()[i]);
                }
            }
        }
        glPixelStorei(GL_UNPACK_ALIGNMENT, size);
    }
    if (mipmaps)
        glGenerateMipmapOES(GL_TEXTURE_2D);
    image->HasChanged();
    unsigned int boundName = 0;
    if (bound != nullptr && bound->m_pData != nullptr)
        boundName = *(unsigned int *)bound->m_pData;
    glBindTexture(GL_TEXTURE_2D, boundName);
    return *(unsigned int *)image->m_pData;
}

// 0x2c19a8: unbinds unit 0 and deletes the texture's name
void DefaultRendererOpenGL11::DestroyTexture(ImageData *image)
{
    if (image != nullptr && image->m_pData != nullptr) {
        Fence();
        int unit = 0;
        SetTexture(unit, nullptr);
        unsigned char *name = image->m_pData;
        glDeleteTextures(1, (unsigned int *)name);
        if (name != nullptr)
            delete[] name;
        image->m_pData = nullptr;
    }
}

// 0x348a10: forced, the texture is made again now (when the image has pixels); otherwise at the end of the frame
void DefaultRendererOpenGL11::UpdateTexture(ImageData *image, bool force)
{
    if (!force) {
        if (m_UpdateTextures.Find(image) == -1)
            m_UpdateTextures.Add(image);
    } else if (image->m_pPixels != nullptr) {
        DestroyTexture(image);
        CreateTexture(image);
    }
}

// 0x348898
void DefaultRendererOpenGL11::RemoveUpdateTexture(ImageData *image)
{
    if (0 < m_UpdateTextures.m_nCount) {
        int index = m_UpdateTextures.Find(image);
        if (-1 < index)
            m_UpdateTextures.RemoveAt(index, 1);
    }
}

// 0x30e2fc: a missing texture is made when the image is loaded (or the white texture stands in for it). Unit 0's
// texturing stays on; the other units turn it on and off with their texture. The batch is drawn before unit 0 changes.
void DefaultRendererOpenGL11::SetTexture(const int &unit, ImageData *image)
{
    if (m_nMaxTextureUnits <= unit)
        return;
    if (image != nullptr || (unit == 0 && (image = m_pDefaultTexture) != nullptr)) {
        if (image->m_pData == nullptr) {
            if (image->m_FileDescriptor.m_eStorage == 4)
                CreateTexture(image);
            else
                image = m_pDefaultTexture;
        }
    }
    if (0 < unit)
        FlushRasterPrimitives();
    SetActiveTextureUnit(unit);
    if (image != nullptr && image->HasChanged())
        UpdateTexture(image, true);
    ImageData *bound = m_pTextures[unit];
    if (bound == image)
        return;
    if (0 < unit) {
        if (image == nullptr) {
            if (bound != nullptr)
                glDisable(GL_TEXTURE_2D);
        } else if (bound == nullptr) {
            glEnable(GL_TEXTURE_2D);
        }
    }
    if (unit == 0)
        FlushRasterPrimitives();
    m_pTextures[unit] = image;
    unsigned int name;
    if (image == nullptr) {
        if (unit != 0)
            return;
        name = 0;
    } else {
        name = 0;
        if (image->m_pData != nullptr)
            name = *(unsigned int *)image->m_pData;
    }
    glBindTexture(GL_TEXTURE_2D, name);
}

// 0x2bae08: on the active unit's texture, when it has one
void DefaultRendererOpenGL11::SetTextureWrapping(TextureWrapping_t wrapping)
{
    if (m_pTextures[m_iActiveTextureUnit] == nullptr)
        return;
    float value = (float)GL_CLAMP_TO_EDGE;
    if (wrapping != 1)
        value = (float)GL_REPEAT;
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, value);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, value);
}

// 0x2ba150: 0 nearest, 1 linear, 2 and 3 mipmapped
void DefaultRendererOpenGL11::SetTextureFiltering(TextureFiltering_t filtering)
{
    if (filtering == 0) {
        glTexParameterf(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, 0.0f);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, (float)GL_NEAREST);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, (float)GL_NEAREST);
    } else if (filtering == 1) {
        glTexParameterf(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, 0.0f);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, (float)GL_LINEAR);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, (float)GL_LINEAR);
    } else if (filtering == 2) {
        glTexParameterf(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, 1.0f);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, (float)GL_LINEAR_MIPMAP_NEAREST);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, (float)GL_LINEAR);
    } else if (filtering == 3) {
        glTexParameterf(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, 1.0f);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, (float)GL_LINEAR_MIPMAP_LINEAR);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, (float)GL_LINEAR);
    }
}

// 0x2ba04c: whether the driver lists ETC1 among its compressed formats
bool DefaultRendererOpenGL11::IsETC1Supported()
{
    int *formats = new int[20];
    glGetIntegerv(GL_NUM_COMPRESSED_TEXTURE_FORMATS, formats);
    int count = formats[0];
    if (20 < count) {
        delete[] formats;
        formats = new int[count];
    }
    glGetIntegerv(GL_COMPRESSED_TEXTURE_FORMATS, formats);
    for (long i = 0; (int)i < count; i++) {
        if (formats[i] == GL_ETC1_RGB8_OES) {
            delete[] formats;
            return true;
        }
    }
    delete[] formats;
    return false;
}

// 0x2d1078
void DefaultRendererOpenGL11::SetProjectionMatrix(Transform &projection)
{
    Renderer::SetProjectionMatrix(projection);
    SetMatrixMode((MatrixMode_t)1);
    glLoadMatrixf(projection.GetValues());
    SetMatrixMode((MatrixMode_t)0);
}

// 0x31910c: scaled by the raster scale; GL counts y from the bottom of the surface
void DefaultRendererOpenGL11::SetViewport(const nwRectT<int> &viewport)
{
    Renderer::SetViewport(viewport);
    nwRectT<int> *present = m_pCurrentContext->GetPresentRect();
    float surfaceHeight = (float)(present->bottom - present->top);
    nwRectT<int> rect;
    rect.left = ToInt((float)viewport.left * m_fRasterScaleX);
    rect.top = ToInt(std::fma(-(float)viewport.bottom, m_fRasterScaleY, surfaceHeight));
    rect.right = rect.left + ToInt((float)(viewport.right - viewport.left) * m_fRasterScaleX);
    rect.bottom = rect.top + ToInt((float)(viewport.bottom - viewport.top) * m_fRasterScaleY);
    System::Configuration::DeviceProfile::TransformCoordinates(rect);
    glViewport(rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top);
}

// 0x2d104c: into the current matrix
void DefaultRendererOpenGL11::SetTransform(Transform &transform)
{
    Renderer::SetTransform(transform);
    glLoadMatrixf(transform.GetValues());
}

// 0x2d72fc
void DefaultRendererOpenGL11::SetColor(int red, int green, int blue, int alpha)
{
    Renderer::SetColor(red, green, blue, alpha);
}

// 0x2bac48: 0 turns depth testing off; 1 less, 2 less or equal, 3 equal
bool DefaultRendererOpenGL11::SetDepthFunc(DepthFunc_t func)
{
    int old = m_iDepthFunc;
    if (Renderer::SetDepthFunc(func)) {
        if (func == 0) {
            glDisable(GL_DEPTH_TEST);
        } else {
            if (old == 0)
                glEnable(GL_DEPTH_TEST);
            if (func == 1)
                glDepthFunc(GL_LESS);
            else if (func == 2)
                glDepthFunc(GL_LEQUAL);
            else if (func == 3)
                glDepthFunc(GL_EQUAL);
        }
    }
    return true;
}

// 0x2ba240
bool DefaultRendererOpenGL11::SetDepthWrite(bool write)
{
    if (Renderer::SetDepthWrite(write))
        glDepthMask(write);
    return true;
}

// 0x2bacc0: only the source picks the GL factors; 1 turns blending off
bool DefaultRendererOpenGL11::SetBlendFunc(BlendFunc_t source, BlendFunc_t destination)
{
    int old = m_iBlendSrc;
    bool changed = Renderer::SetBlendFunc(source, destination);
    if (!changed)
        return changed;
    if (source == 1) {
        glDisable(GL_BLEND);
        return changed;
    }
    if (old == 1)
        glEnable(GL_BLEND);
    switch ((int)source) {
    case 0:
    case 2: glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); break;
    case 3: glBlendFunc(GL_ONE, GL_ONE); break;
    case 4: glBlendFunc(GL_SRC_ALPHA, GL_ONE); break;
    case 5: glBlendFunc(GL_ONE_MINUS_SRC_ALPHA, GL_ONE); break;
    case 6: glBlendFunc(GL_DST_COLOR, GL_ZERO); break;
    case 7: glBlendFunc(GL_DST_ALPHA, GL_ZERO); break;
    default: break;
    }
    return changed;
}

// 0x2bae78: 0 off, 1 back faces, others front faces
bool DefaultRendererOpenGL11::SetCulling(Culling_t culling)
{
    if (Renderer::SetCulling(culling)) {
        if (culling == 0) {
            glDisable(GL_CULL_FACE);
        } else {
            glEnable(GL_CULL_FACE);
            glCullFace(culling == 1 ? GL_BACK : GL_FRONT);
        }
    }
    return true;
}

// 0x2bad7c
bool DefaultRendererOpenGL11::EnableScissorTest(bool enable)
{
    if (Renderer::EnableScissorTest(enable)) {
        if (enable)
            glEnable(GL_SCISSOR_TEST);
        else
            glDisable(GL_SCISSOR_TEST);
    }
    return true;
}

// 0x3a3e7c: the arrays are pointed at the set vertex data (offsets into the bound vertex buffer), then drawn.
// Wireframe mode draws the triangles' edges again as lines, untextured, in the wireframe colour.
void DefaultRendererOpenGL11::DrawPrimitives(PrimitiveType_t type, int count, const void *indices)
{
    if (m_Clip.right - m_Clip.left < 0 || m_Clip.bottom - m_Clip.top < 0 || count == 0)
        return;
    Renderer::DrawPrimitives(type, count, indices);
    const char *base = (const char *)m_pVertexData;
    if ((m_iRenderMode & 1) != 0) {
        EnableVertexAttribArray((VertexAttribArray_t)0, true, count == 0);
        const char *data = (const char *)m_PositionPointer.m_pData;
        if (0 < m_nBoundBuffer)
            data = (const char *)(data - base);
        glVertexPointer(m_PositionPointer.m_nSize, ELEM_TYPES_GL[m_PositionPointer.m_nType], m_PositionPointer.m_nStride, data);
        if (m_NormalPointer.m_nSize < 1) {
            EnableVertexAttribArray((VertexAttribArray_t)1, false, false);
        } else {
            EnableVertexAttribArray((VertexAttribArray_t)1, true, false);
            data = (const char *)m_NormalPointer.m_pData;
            if (0 < m_nBoundBuffer)
                data = (const char *)(data - base);
            glNormalPointer(ELEM_TYPES_GL[m_NormalPointer.m_nType], m_NormalPointer.m_nStride, data);
        }
        for (int unit = m_nMaxTextureUnits - 1; 0 <= unit; unit--) {
            AttribPointer &pointer = m_TexCoordPointers[unit];
            if (pointer.m_nSize < 1) {
                EnableVertexAttribArray((VertexAttribArray_t)(unit + 3), false, false);
            } else {
                EnableVertexAttribArray((VertexAttribArray_t)(unit + 3), true, false);
                data = (const char *)pointer.m_pData;
                if (0 < m_nBoundBuffer)
                    data = (const char *)(data - base);
                glTexCoordPointer(pointer.m_nSize, ELEM_TYPES_GL[pointer.m_nType], pointer.m_nStride, data);
            }
        }
        EnableVertexAttribArray((VertexAttribArray_t)2, true, false);
        data = (const char *)m_ColorPointer.m_pData;
        if (0 < m_nBoundBuffer)
            data = (const char *)(data - base);
        glColorPointer(m_ColorPointer.m_nSize, ELEM_TYPES_GL[m_ColorPointer.m_nType], m_ColorPointer.m_nStride, data);
        if (m_WeightPointer.m_nSize < 1) {
            EnableVertexAttribArray((VertexAttribArray_t)11, false, false);
        } else {
            EnableVertexAttribArray((VertexAttribArray_t)11, true, false);
            data = (const char *)m_WeightPointer.m_pData;
            if (0 < m_nBoundBuffer)
                data = (const char *)(data - base);
            glWeightPointerOES(m_WeightPointer.m_nSize, GL_FLOAT, m_WeightPointer.m_nStride, data);
        }
        if (m_MatrixIndexPointer.m_nSize < 1) {
            EnableVertexAttribArray((VertexAttribArray_t)12, false, false);
        } else {
            EnableVertexAttribArray((VertexAttribArray_t)12, true, false);
            data = (const char *)m_MatrixIndexPointer.m_pData;
            if (0 < m_nBoundBuffer)
                data = (const char *)(data - base);
            glMatrixIndexPointerOES(m_MatrixIndexPointer.m_nSize, GL_UNSIGNED_BYTE, m_MatrixIndexPointer.m_nStride, data);
        }
        glDrawElements(PRIMITIVE_TYPES_GL[type], count, GL_UNSIGNED_SHORT, indices);
    }
    if (((m_iRenderMode >> 5) & 1) != 0 && PRIMITIVE_TYPES_GL[type] == GL_TRIANGLES) {
        int unit = 1;
        SetTexture(unit, nullptr);
        unit = 0;
        SetTexture(unit, nullptr);
        long long none = 0;
        BindCompiledVertexData(none);
        m_WireframeColors.Resize((unsigned int)count);
        for (long i = 0; (int)i < m_WireframeColors.m_nCount; i++)
            m_WireframeColors[(int)i] = m_WireframeColor;
        m_WireframeIndices.Resize((unsigned int)(count << 1));
        m_WireframeIndices.Resize(0);
        const unsigned short *triangle = (const unsigned short *)indices;
        for (int i = 0; i < count / 3; i++) {
            m_WireframeIndices.Add(triangle[0]);
            m_WireframeIndices.Add(triangle[1]);
            m_WireframeIndices.Add(triangle[1]);
            m_WireframeIndices.Add(triangle[2]);
            m_WireframeIndices.Add(triangle[2]);
            m_WireframeIndices.Add(triangle[0]);
            triangle = triangle + 3;
        }
        EnableVertexAttribArray((VertexAttribArray_t)0, true, false);
        EnableVertexAttribArray((VertexAttribArray_t)2, true, false);
        EnableVertexAttribArray((VertexAttribArray_t)1, 0 < m_NormalPointer.m_nSize, false);
        EnableVertexAttribArray((VertexAttribArray_t)3, false, false);
        EnableVertexAttribArray((VertexAttribArray_t)4, false, false);
        EnableVertexAttribArray((VertexAttribArray_t)5, false, false);
        EnableVertexAttribArray((VertexAttribArray_t)6, false, false);
        EnableVertexAttribArray((VertexAttribArray_t)12, 0 < m_MatrixIndexPointer.m_nSize, false);
        EnableVertexAttribArray((VertexAttribArray_t)11, 0 < m_WeightPointer.m_nSize, false);
        const char *data = (const char *)m_PositionPointer.m_pData;
        if (0 < m_nBoundBuffer)
            data = (const char *)(data - (const char *)m_pVertexData);
        glVertexPointer(m_PositionPointer.m_nSize, ELEM_TYPES_GL[m_PositionPointer.m_nType], m_PositionPointer.m_nStride, data);
        glColorPointer(4, GL_UNSIGNED_BYTE, 0, m_WireframeColors.m_nCount != 0 ? m_WireframeColors.m_Items.data() : nullptr);
        if (0 < m_NormalPointer.m_nSize) {
            data = (const char *)m_NormalPointer.m_pData;
            if (0 < m_nBoundBuffer)
                data = (const char *)(data - (const char *)m_pVertexData);
            glNormalPointer(ELEM_TYPES_GL[m_NormalPointer.m_nType], m_NormalPointer.m_nStride, data);
        }
        if (0 < m_WeightPointer.m_nSize) {
            data = (const char *)m_WeightPointer.m_pData;
            if (0 < m_nBoundBuffer)
                data = (const char *)(data - (const char *)m_pVertexData);
            glWeightPointerOES(m_WeightPointer.m_nSize, GL_FLOAT, m_WeightPointer.m_nStride, data);
        }
        if (0 < m_MatrixIndexPointer.m_nSize) {
            data = (const char *)m_MatrixIndexPointer.m_pData;
            if (0 < m_nBoundBuffer)
                data = (const char *)(data - (const char *)m_pVertexData);
            glMatrixIndexPointerOES(m_MatrixIndexPointer.m_nSize, GL_UNSIGNED_BYTE, m_MatrixIndexPointer.m_nStride, data);
        }
        glDrawElements(GL_LINES, m_WireframeIndices.m_nCount, GL_UNSIGNED_SHORT,
                       m_WireframeIndices.m_nCount != 0 ? m_WireframeIndices.m_Items.data() : nullptr);
    }
}

// 0x30c7d0: one line in the current colour, through the 3D path (its normals are left as allocated)
void DefaultRendererOpenGL11::DrawLine(const Vector3 &from, const Vector3 &to)
{
    m_pLineVertices[0].x = from.x;
    m_pLineVertices[0].y = from.y;
    m_pLineVertices[0].z = from.z;
    m_pLineVertices[1].x = to.x;
    m_pLineVertices[1].y = to.y;
    m_pLineVertices[1].z = to.z;
    Color color = m_Color * m_ColorModulate;
    for (int i = 0; i < 2; i++) {
        m_pLineVertices[i].color[0] = color.r;
        m_pLineVertices[i].color[1] = color.g;
        m_pLineVertices[i].color[2] = color.b;
        m_pLineVertices[i].color[3] = color.a;
    }
    m_pLineVertices[0].u = 0.0f;
    m_pLineVertices[0].v = 0.0f;
    m_pLineVertices[1].u = 1.0f;
    m_pLineVertices[1].v = 0.0f;
    m_pLineIndices[0] = 0;
    m_pLineIndices[1] = 1;
    long long none = 0;
    BindCompiledVertexData(none);
    int count = 2;
    SetVertexData(0, m_pLineVertices, VertexFormat::FORMAT_V3FC4BN3FT2F, count);
    SetIndexData(m_pLineIndices, count);
    DrawPrimitives((PrimitiveType_t)1, count, m_pLineIndices);
}

// 0x2c1a18: points and lines share the size
void DefaultRendererOpenGL11::SetPointSize(const float &size)
{
    if (size != m_fPointSize) {
        Fence();
        glPointSize(size);
        glLineWidth(size);
        m_fPointSize = size;
    }
}

// 0x2bb0f8: alpha testing is on while the reference is above 0, passing alpha above it
bool DefaultRendererOpenGL11::SetAlphaRef(const float &reference)
{
    float old = m_fAlphaRef;
    bool changed = Renderer::SetAlphaRef(reference);
    if (changed) {
        if (0.0f < m_fAlphaRef && old == 0.0f)
            glEnable(GL_ALPHA_TEST);
        if (0.0f < old && m_fAlphaRef == 0.0f)
            glDisable(GL_ALPHA_TEST);
        if (0.0f < m_fAlphaRef)
            glAlphaFunc(GL_GREATER, m_fAlphaRef);
    }
    return changed;
}

// 0x30dd9c: not a virtual (the matrix is not const), and never called. The matrix is loaded into whichever matrix is
// current, as SetMatrixMode leaves the texture mode (2) to the caller.
bool DefaultRendererOpenGL11::SetTextureMatrix(const int &unit, Matrix &matrix)
{
    bool changed = Renderer::SetTextureMatrix(unit, matrix);
    if (changed) {
        SetActiveTextureUnit(unit);
        SetMatrixMode((MatrixMode_t)2);
        glLoadMatrixf(matrix.GetValues());
        SetMatrixMode((MatrixMode_t)0);
        m_TextureMatrices[unit] = matrix;
    }
    return changed;
}

// 0x30de38: 3 replaces; 1 is a dot product of the vertex colour and the texture (bump mapping); 0 sets up a modulating
// combiner without switching the mode to it
void DefaultRendererOpenGL11::SetTextureCombiner(const unsigned int &unit, TextureCombiners_t combiner)
{
    int *combiners = m_TextureCombiners.m_Items.data();
    if (combiners[(int)unit] == (int)combiner)
        return;
    combiners[(int)unit] = combiner;
    int textureUnit = (int)unit;
    SetActiveTextureUnit(textureUnit);
    if (combiner == 3) {
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, (float)GL_REPLACE);
    } else if (combiner == 1) {
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);
        glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_DOT3_RGB);
        glTexEnvi(GL_TEXTURE_ENV, GL_SRC0_RGB, GL_PRIMARY_COLOR);
        glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_RGB, GL_SRC_COLOR);
        glTexEnvi(GL_TEXTURE_ENV, GL_SRC1_RGB, GL_TEXTURE);
        glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND1_RGB, GL_SRC_COLOR);
    } else if (combiner == 0) {
        glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE);
        glTexEnvi(GL_TEXTURE_ENV, GL_SRC0_RGB, GL_PREVIOUS);
        glTexEnvi(GL_TEXTURE_ENV, GL_SRC1_RGB, GL_TEXTURE);
        glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_RGB, GL_SRC_COLOR);
        glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND1_RGB, GL_SRC_COLOR);
        glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_MODULATE);
        glTexEnvi(GL_TEXTURE_ENV, GL_SRC0_ALPHA, GL_PREVIOUS);
        glTexEnvi(GL_TEXTURE_ENV, GL_SRC1_ALPHA, GL_TEXTURE);
        glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_ALPHA, GL_SRC_ALPHA);
        glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND1_ALPHA, GL_SRC_ALPHA);
    }
}

// 0x2ba274: the game returns glColorMask's leftover register; the port returns false
bool DefaultRendererOpenGL11::SetColorMask(bool red, bool green, bool blue, bool alpha)
{
    glColorMask(red, green, blue, alpha);
    return false;
}

// 0x2baec8: turning it on also clears the clear value and opens the mask
bool DefaultRendererOpenGL11::EnableStencil(bool enable)
{
    bool changed = Renderer::EnableStencil(enable);
    if (changed) {
        if (enable) {
            glEnable(GL_STENCIL_TEST);
            glClearStencil(0);
            glStencilMask(0xffff);
        } else {
            glDisable(GL_STENCIL_TEST);
        }
    }
    return changed;
}

// 0x2baf24: 0 and below turn stenciling off; the mask is the game's 0x80000001
bool DefaultRendererOpenGL11::SetStencilFunc(StencilFunc_t func, int reference)
{
    bool changed = Renderer::SetStencilFunc(func, reference);
    if (changed) {
        if (func < 1) {
            EnableStencil(false);
        } else {
            EnableStencil(true);
            glStencilFunc(stencil_funcs[func], reference, 0x80000001u);
        }
    }
    return changed;
}

// 0x2bafa8
bool DefaultRendererOpenGL11::SetStencilOp(StencilOp_t fail, StencilOp_t zFail, StencilOp_t zPass)
{
    bool changed = Renderer::SetStencilOp(fail, zFail, zPass);
    if (changed)
        glStencilOp(stencil_ops[fail], stencil_ops[zFail], stencil_ops[zPass]);
    return changed;
}

// 0x2ba2d0: the set vertex data (or the raster batch) into a vertex buffer, made on first use
void DefaultRendererOpenGL11::CompileVertexData(long long &handle, bool raster)
{
    const void *data = m_pVertexData;
    long long size;
    if (raster) {
        data = m_RasterVertices.m_Items.data();
        size = (long long)m_RasterVertices.m_nCount * 20;
    } else {
        size = (long long)(m_nVertexCount * (int)VertexFormat::__struct_sizes[m_iVertexFormat]);
    }
    if (handle < 1) {
        unsigned int name;
        glGenBuffers(1, &name);
        handle = (long long)name;
        glBindBuffer(GL_ARRAY_BUFFER, name);
        glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)size, data, raster ? GL_DYNAMIC_DRAW : GL_STATIC_DRAW);
        m_nBoundBuffer = (int)handle;
    } else {
        BindCompiledVertexData(handle);
    }
    glBufferSubData(GL_ARRAY_BUFFER, 0, (GLsizeiptr)size, data);
}

// 0x2ba288: 0 goes back to client memory
void DefaultRendererOpenGL11::BindCompiledVertexData(const long long &handle)
{
    if ((long long)m_nBoundBuffer != handle) {
        glBindBuffer(GL_ARRAY_BUFFER, (unsigned int)handle);
        m_nBoundBuffer = (int)handle;
    }
}

// 0x2ba3b8
void DefaultRendererOpenGL11::DeleteCompiledVertexData(const long long &handle)
{
    if (0 < handle) {
        if (handle == (long long)m_nBoundBuffer) {
            glBindBuffer(GL_ARRAY_BUFFER, 0);
            m_nBoundBuffer = 0;
        }
        unsigned int name = (unsigned int)handle;
        glDeleteBuffers(1, &name);
    }
}

// 0x2bb004: only modelview (0) and projection (1) reach GL; for the others it returns false, so the texture matrix
// (2) is loaded into whichever matrix is current
bool DefaultRendererOpenGL11::SetMatrixMode(MatrixMode_t mode)
{
    bool changed = Renderer::SetMatrixMode(mode);
    if (changed) {
        if (mode < 2) {
            EnableMatrixPalette(false);
            glMatrixMode(MATRIX_MODES_GL[mode]);
        } else {
            changed = false;
        }
    }
    return changed;
}

// 0x2bb06c: a texture coordinate array (3 to 10) picks its client unit first, whatever the state
bool DefaultRendererOpenGL11::EnableVertexAttribArray(VertexAttribArray_t array, bool enable, bool force)
{
    if ((unsigned int)(array - 3) < 8)
        glClientActiveTexture(GL_TEXTURE0 - 3 + array);
    bool changed = Renderer::EnableVertexAttribArray(array, enable, force);
    if (changed) {
        if (enable)
            glEnableClientState(VERTEX_ARRAYS_GL[array]);
        else
            glDisableClientState(VERTEX_ARRAYS_GL[array]);
    }
    return changed;
}

// 0x30c228: y from the bottom of the surface. The game returns glScissor's leftover register; the port returns 0.
int DefaultRendererOpenGL11::SetScissorRect(int x, int y, int width, int height)
{
    if (0 < height && 0 < width) {
        nwRectT<int> *present = m_pCurrentContext->GetPresentRect();
        glScissor(x, (present->bottom - present->top) - (y + height), width, height);
    }
    return 0;
}

// 0x2badbc: GL is told when the state changed (the base returns whether it stayed the same)
bool DefaultRendererOpenGL11::EnableMatrixPalette(bool enable)
{
    bool same = Renderer::EnableMatrixPalette(enable);
    if (!same) {
        if (enable)
            glEnable(GL_MATRIX_PALETTE_OES);
        else
            glDisable(GL_MATRIX_PALETTE_OES);
    }
    return same;
}

// 0x2ba0ec: the extension check's answer is not used. A driver without the matrix palette leaves the value alone;
// the game's is then whatever was on the stack, the port's 0.
int DefaultRendererOpenGL11::GetMaxPaletteMatrices()
{
    m_pDefaultContext->SupportsFeature((char *)"OES_extended_matrix_palette");
    int count = 0;
    glGetIntegerv(GL_MAX_PALETTE_MATRICES_OES, &count);
    return count;
}

// 0x388a68: copies a rectangle of the surface into the image's texture, growing it (and its pixel buffer) to the
// power-of-2 size first when needed (the old pixel buffer is not freed, as in the game). The game returns glCopyTexSubImage2D's leftover register; the port returns 0.
int DefaultRendererOpenGL11::CopyPixelsToTexture(int x, int y, int width, int height, ImageData *&image)
{
    if (height == 0 || width == 0)
        return 0;
    int imageHeight = height;
    int imageWidth = width;
    if (image == nullptr)
        image = new ImageData();
    int textureWidth = ImageData::NormalizeImageDimension(imageWidth);
    int textureHeight = ImageData::NormalizeImageDimension(imageHeight);
    if (image->m_nTextureWidth < textureWidth || image->m_nTextureHeight < textureHeight) {
        DestroyTexture(image);
        image->m_iWidth = imageWidth;
        image->m_iHeight = imageHeight;
        image->m_nTextureWidth = textureWidth;
        image->m_nTextureHeight = textureHeight;
        image->m_iDataSize = textureWidth * textureHeight * 4;
        ImageData *grown = image;
        int bytes = grown->m_iDataSize;
        grown->m_pPixels = new unsigned char[(long)bytes];
        image->m_bAutoMipmaps = false;
        CreateTexture(image);
    }
    image->m_iWidth = imageWidth;
    image->m_iHeight = imageHeight;
    int unit = 0;
    SetTexture(unit, image);
    nwRectT<int> *present = m_pCurrentContext->GetPresentRect();
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, x, ((present->bottom - present->top) - y) - imageHeight,
                        textureWidth, textureHeight);
    return 0;
}

// 0x2b8d08
void DefaultRendererOpenGL11::SetDepthRange(const float &zNear, const float &zFar)
{
    m_fDepthNear = zNear;
    m_fDepthFar = zFar;
}

// 0x3177b8: "safe" is taken and does nothing; anything else goes to the daemon
bool DefaultRendererOpenGL11::DaemonRunCommand(String &command)
{
    if (command.Equals("safe"))
        return true;
    return KernelDaemon::DaemonRunCommand(command);
}

// 0x30dbe0: the GL state the game starts from: texturing, depth testing (less), alpha blending, no fog or lighting,
// the position, colour and first texture coordinate arrays on
void DefaultRendererOpenGL11::SetupDefaultStates()
{
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);
    glHint(GL_GENERATE_MIPMAP_HINT, GL_NICEST);
    glDisable(GL_FOG);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, (float)GL_MODULATE);
    glDisable(GL_LIGHTING);
    glDisable(GL_COLOR_MATERIAL);
    m_pTextures[0] = nullptr;
    m_pTextures[1] = nullptr;
    m_pTextures[2] = nullptr;
    m_pTextures[3] = nullptr;
    for (int i = 0; i != 15; i++)
        EnableVertexAttribArray((VertexAttribArray_t)i, false, true);
    EnableVertexAttribArray((VertexAttribArray_t)0, true, true);
    EnableVertexAttribArray((VertexAttribArray_t)3, true, true);
    EnableVertexAttribArray((VertexAttribArray_t)2, true, true);
    EnableVertexAttribArray((VertexAttribArray_t)1, false, true);
    glEnable(GL_DEPTH_TEST);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
}

// 0x33e200
void DefaultRendererOpenGL11::SetupStateVariables()
{
    m_pLineVertices = new VertexFormat::VT_V3FC4BN3FT2F[2];
    m_pLineIndices = new unsigned short[2];
    m_iActiveTextureUnit = -1;
    glGetIntegerv(GL_MAX_TEXTURE_UNITS, &m_nMaxTextureUnits);
    m_pVertexData = nullptr;
    m_nVertexCount = 0;
    m_iVertexFormat = VertexFormat::FORMAT_V2FC4BT2F;
    m_nBoundBuffer = -1;
    m_TextureCombiners.Resize(4);
    for (long i = 0; (int)i < m_TextureCombiners.m_nCount; i++)
        m_TextureCombiners[(int)i] = -1;
    m_nCompiledVertexData = -1;
    for (long i = 0; i != 15; i++)
        m_bVertexAttribEnabled[i] = false;
}

// 0x30dd48: units past the driver's count are ignored
void DefaultRendererOpenGL11::SetActiveTextureUnit(const int &unit)
{
    int wanted = unit;
    if (m_iActiveTextureUnit != wanted && wanted < m_nMaxTextureUnits) {
        glActiveTexture(GL_TEXTURE0 + wanted);
        m_iActiveTextureUnit = unit;
    }
}

// 0x414b10: never called by the game; Renderer::FillRect, the one it uses, draws the white texture's 4x4 instead of
// this 8x8
void DefaultRendererOpenGL11::FillRect(int x, int y, int width, int height)
{
    int unit = 0;
    SetTexture(unit, nullptr);
    DrawTexi(x, y, width, height, 0, 0, 8, 8, 0, 0);
}

} } }
