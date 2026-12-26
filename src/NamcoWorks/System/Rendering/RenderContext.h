// NamcoWorks::System::Rendering::RenderContext (libfmk.so, arm64): a surface the renderer draws to
#pragma once
#include "NamcoWorks/System/Reflection/nwObject.h"
#include "NamcoWorksApi/Types/Array.h"
#include "NamcoWorksApi/Types/Rect.h"

namespace NamcoWorks { namespace System {
namespace Importers { class ImageData; }
namespace Rendering {

class Renderer;

class RenderContext : public Reflection::nwObject
{
public:
    // Bits per channel, then depth and stencil bits
    struct FrameBufferFormat_t {
        unsigned char red, green, blue, alpha, depth, stencil;
    };

    static FrameBufferFormat_t RGBA565D16S8;    // 0x5bd618: 5, 6, 5, 8, 16, 0 (no stencil, despite the name)
    static FrameBufferFormat_t RGBA565D16;      // 0x5bd620: 5, 6, 5, 8, 16, 0
    static FrameBufferFormat_t RGBA8D16S8;      // 0x5bd628
    static FrameBufferFormat_t RGBA8D24S8;      // 0x5bd630
    static FrameBufferFormat_t RGBA8D24;        // 0x5bd638
    static FrameBufferFormat_t RGBA8D16;        // 0x5bd640
    static FrameBufferFormat_t RGBADEFAULT;     // 0x5bd648: all 255
    static FrameBufferFormat_t RGBAINVALID;     // 0x5bd650: all 0
    static Reflection::ClassDesc *CD;
    static bool m_bOffscreenWorks;              // not in the game: whether the driver could draw into the last texture

    FrameBufferFormat_t m_Format;                       // 0x0a
    void *m_pHandle;                                    // 0x10
    void *m_pUnknown18;                                 // 0x18
    NamcoWorksApi::Types::nwRectT<int> m_PresentRect;   // 0x20
    bool m_bOffscreen;                                  // 0x30
    Importers::ImageData *m_pAttachedTexture;           // 0x38
    Renderer *m_pRenderer;                              // 0x40
    NamcoWorksApi::Types::Array<void *> m_Unknown48;    // 0x48

    RenderContext();
    RenderContext(Renderer *renderer, bool offscreen, NamcoWorksApi::Types::nwRectT<int> &presentRect);
    ~RenderContext() override;
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
    NamcoWorksApi::Types::String GetDescription() override;

    virtual bool CreateContext(Renderer *renderer, void *window, FrameBufferFormat_t &format, void *shared);  // 0x80
    virtual RenderContext *CreateCompatibleContext(const int &width, const int &height);                     // 0x88
    virtual RenderContext *CreateCompatibleContext(Importers::ImageData *image);                             // 0x90
    virtual bool Destroy();                                                                                    // 0x98
    virtual void SetActive();                                                                                  // 0xa0
    virtual bool IsValid();                                                                                    // 0xa8
    virtual void SetHandle(void *handle);                                                                      // 0xb0
    virtual void *GetHandle();                                                                                 // 0xb8
    virtual NamcoWorksApi::Types::String GetVersion();                                                         // 0xc0
    virtual bool SupportsFeature(char *feature);                                                               // 0xc8
    virtual void *GetFunctionPointer(char *name);                                                              // 0xd0
    virtual bool PresentBuffer();                                                                              // 0xd8
    virtual void AttachTexture();                                                                              // 0xe0
    virtual Importers::ImageData *GetAttachedTexture(bool create);                                             // 0xe8

    FrameBufferFormat_t *GetFrameBufferFormat();
    NamcoWorksApi::Types::nwRectT<int> *GetPresentRect();
};

} } }
