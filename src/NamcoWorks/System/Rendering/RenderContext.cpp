#include "NamcoWorks/System/Rendering/RenderContext.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"

namespace NamcoWorks { namespace System { namespace Rendering {

using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::nwRectT;
using NamcoWorksApi::Types::Color;

RenderContext::FrameBufferFormat_t RenderContext::RGBA565D16S8 = {5, 6, 5, 8, 16, 0};
RenderContext::FrameBufferFormat_t RenderContext::RGBA565D16 = {5, 6, 5, 8, 16, 0};
RenderContext::FrameBufferFormat_t RenderContext::RGBA8D16S8 = {8, 8, 8, 8, 16, 8};
RenderContext::FrameBufferFormat_t RenderContext::RGBA8D24S8 = {8, 8, 8, 8, 24, 8};
RenderContext::FrameBufferFormat_t RenderContext::RGBA8D24 = {8, 8, 8, 8, 24, 0};
RenderContext::FrameBufferFormat_t RenderContext::RGBA8D16 = {8, 8, 8, 8, 16, 0};
RenderContext::FrameBufferFormat_t RenderContext::RGBADEFAULT = {255, 255, 255, 255, 255, 255};
RenderContext::FrameBufferFormat_t RenderContext::RGBAINVALID = {0, 0, 0, 0, 0, 0};
Reflection::ClassDesc *RenderContext::CD;
bool RenderContext::m_bOffscreenWorks = true;

// 0x35d8a4
RenderContext::RenderContext()
{
    m_PresentRect = nwRectT<int>();
    m_pAttachedTexture = nullptr;
    m_pHandle = nullptr;
    m_pUnknown18 = nullptr;
    m_pRenderer = nullptr;
    m_bOffscreen = false;
    m_Format = RGBAINVALID;
}

// 0x35da24
RenderContext::RenderContext(Renderer *renderer, bool offscreen, nwRectT<int> &presentRect)
{
    m_PresentRect = nwRectT<int>();
    m_pAttachedTexture = nullptr;
    m_pHandle = nullptr;
    m_pUnknown18 = nullptr;
    m_pRenderer = renderer;
    m_bOffscreen = offscreen;
    m_Format = RGBAINVALID;
    m_PresentRect.Set(presentRect);
}

// 0x3659b4: Destroy is called directly, not through the vtable
RenderContext::~RenderContext()
{
    RenderContext::Destroy();
}

// 0x2b3220
Reflection::ClassDesc *RenderContext::GetCD()
{
    return CD;
}

// 0x360b80
bool RenderContext::IsKindOf(char *name)
{
    return IsKindOf(Reflection::ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x357fc8
bool RenderContext::IsKindOf(Reflection::ClassDesc *desc)
{
    return Reflection::ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x32a268
String RenderContext::GetDescription()
{
    return String("no description");
}

// 0x2b86e8: only keeps the renderer
bool RenderContext::CreateContext(Renderer *renderer, void *, FrameBufferFormat_t &, void *)
{
    m_pRenderer = renderer;
    return false;
}

// 0x2b86f4
RenderContext *RenderContext::CreateCompatibleContext(const int &, const int &)
{
    return nullptr;
}

// 0x2f2108: the image's size
RenderContext *RenderContext::CreateCompatibleContext(Importers::ImageData *image)
{
    int width = image->m_iWidth;
    int height = image->m_iHeight;
    return CreateCompatibleContext(width, height);
}

// 0x2b86fc: the attached texture is destroyed in the renderer and deleted
bool RenderContext::Destroy()
{
    if (m_pAttachedTexture != nullptr)
        m_pRenderer->DestroyTexture(m_pAttachedTexture);
    if (m_pAttachedTexture != nullptr) {
        delete m_pAttachedTexture;
        m_pAttachedTexture = nullptr;
    }
    return false;
}

// 0x2b8748
void RenderContext::SetActive()
{
}

// 0x2b876c
bool RenderContext::IsValid()
{
    return m_pHandle != nullptr;
}

// 0x2b8754
void RenderContext::SetHandle(void *handle)
{
    m_pHandle = handle;
}

// 0x2b874c
void *RenderContext::GetHandle()
{
    return m_pHandle;
}

// 0x32a298
String RenderContext::GetVersion()
{
    return String("no version");
}

// 0x2b875c
bool RenderContext::SupportsFeature(char *)
{
    return false;
}

// 0x2b8764
void *RenderContext::GetFunctionPointer(char *)
{
    return nullptr;
}

// 0x2b877c
bool RenderContext::PresentBuffer()
{
    return false;
}

// 0x388844: a black texture the size of the present rectangle, made in the renderer
void RenderContext::AttachTexture()
{
    if (m_pAttachedTexture != nullptr)
        m_pRenderer->DestroyTexture(m_pAttachedTexture);
    if (m_pAttachedTexture != nullptr) {
        delete m_pAttachedTexture;
        m_pAttachedTexture = nullptr;
    }
    Importers::ImageData *image = new Importers::ImageData();
    m_pAttachedTexture = image;
    image->m_iWidth = m_PresentRect.right - m_PresentRect.left;
    m_pAttachedTexture->m_iHeight = m_PresentRect.bottom - m_PresentRect.top;
    m_pAttachedTexture->m_bAutoMipmaps = false;
    m_pAttachedTexture->Fill(Color::BLACK);
    m_pRenderer->CreateTexture(m_pAttachedTexture);
}

// 0x2b8784: the argument is not used
Importers::ImageData *RenderContext::GetAttachedTexture(bool)
{
    return m_pAttachedTexture;
}

// 0x30c218
RenderContext::FrameBufferFormat_t *RenderContext::GetFrameBufferFormat()
{
    return &m_Format;
}

// 0x30c220
nwRectT<int> *RenderContext::GetPresentRect()
{
    return &m_PresentRect;
}

} } }
