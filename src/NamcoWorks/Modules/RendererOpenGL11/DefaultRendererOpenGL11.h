// NamcoWorks::Modules::RendererOpenGL11 (libfmk.so, arm64): the OpenGL ES 1.1 renderer, the backend the game runs on,
// and its render context. The game's GL calls are kept one for one; Platform/GLES11 maps them to the desktop driver.
#pragma once
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorks/System/Rendering/RenderContext.h"

namespace NamcoWorks { namespace Modules { namespace RendererOpenGL11 {

// The tables the backend turns the engine's numbers into GL values with
extern unsigned int stencil_ops[6];         // 0x4ba020
extern unsigned int stencil_funcs[8];       // 0x4ba040
extern unsigned int VERTEX_ARRAYS_GL[15];   // 0x4ba060: by VertexAttribArray_t
extern unsigned int MATRIX_MODES_GL[35];    // 0x4ba0a0: modelview, projection, texture, then the palette matrices
extern unsigned int PRIMITIVE_TYPES_GL[5];  // 0x4ba130
extern unsigned int ELEM_TYPES_GL[3];       // 0x4ba150: by VertexFormat::ElementType_t
extern unsigned int RENDERER_MAIN_RENDERBUFFER; // 0x4bd350: 0, never written
extern unsigned int RENDERER_MAIN_FRAMEBUFFER;  // 0x4bd354: 0, never written

int NEXT_POW2(const int &value);
void InitPrototypes(System::Rendering::RenderContext *context);

// The window's surface, or an offscreen one drawn into a texture (0x80 bytes). m_pHandle points to two GL names, the
// framebuffer and the renderbuffer.
class RenderContextOGLES11Android : public System::Rendering::RenderContext
{
public:
    void *m_pUnknown78;     // 0x78: cleared, never read

    static System::Reflection::ClassDesc *CD;

    RenderContextOGLES11Android();
    RenderContextOGLES11Android(System::Rendering::Renderer *renderer, bool offscreen, NamcoWorksApi::Types::nwRectT<int> &presentRect);
    ~RenderContextOGLES11Android() override;
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    NamcoWorksApi::Types::String GetDescription() override;

    bool CreateContext(System::Rendering::Renderer *renderer, void *window, FrameBufferFormat_t &format, void *shared) override;
    System::Rendering::RenderContext *CreateCompatibleContext(const int &width, const int &height) override;
    System::Rendering::RenderContext *CreateCompatibleContext(System::Importers::ImageData *image) override;
    bool Destroy() override;
    void SetActive() override;
    bool IsValid() override;
    NamcoWorksApi::Types::String GetVersion() override;
    bool SupportsFeature(char *feature) override;
    void *GetFunctionPointer(char *name) override;
    bool PresentBuffer() override;
    void AttachTexture() override;

    unsigned int *CreateFrameBuffer(System::Importers::ImageData *image);
    void PrintLastError();
};

// 0x750 bytes
class DefaultRendererOpenGL11 : public System::Rendering::Renderer
{
public:
    System::Rendering::VertexFormat::VT_V3FC4BN3FT2F *m_pLineVertices;    // 0x6a0: the two ends of DrawLine
    unsigned short *m_pLineIndices;                 // 0x6a8
    int m_iActiveTextureUnit;                       // 0x6b0: -1 until a unit is chosen
    int m_nBoundBuffer;                             // 0x6b4: the bound vertex buffer, -1 at the start
    NamcoWorksApi::Types::Array<unsigned short> m_WireframeIndices;          // 0x6b8: the edges of the triangles
    NamcoWorksApi::Types::Array<NamcoWorksApi::Types::Color> m_WireframeColors;   // 0x6e8
    NamcoWorksApi::Types::Array<int> m_TextureCombiners;                    // 0x718: per unit, -1 until set
    long long m_nCompiledVertexData;                // 0x748: -1; only deleted at the end

    static System::Reflection::ClassDesc *CD;

    DefaultRendererOpenGL11();
    ~DefaultRendererOpenGL11() override;
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    NamcoWorksApi::Types::String GetDescription() override;
    int Start() override;
    int Stop() override;

    void FlushRasterPrimitives() override;
    System::Rendering::RenderContext *CreateDefaultRenderContext() override;
    void DestroyDefaultRenderContext() override;
    void BeginFrame() override;
    void EndFrame() override;
    void Clear() override;
    void Clear(int red, int green, int blue) override;
    void ClearDepth() override;
    unsigned int CreateTexture(System::Importers::ImageData *image) override;
    void DestroyTexture(System::Importers::ImageData *image) override;
    void UpdateTexture(System::Importers::ImageData *image, bool force) override;
    void RemoveUpdateTexture(System::Importers::ImageData *image) override;
    void SetTexture(const int &unit, System::Importers::ImageData *image) override;
    void SetTextureWrapping(System::Rendering::TextureWrapping_t wrapping) override;
    void SetTextureFiltering(System::Rendering::TextureFiltering_t filtering) override;
    bool IsETC1Supported() override;
    void SetProjectionMatrix(NamcoWorksApi::Math::Transform &projection) override;
    void SetViewport(const NamcoWorksApi::Types::nwRectT<int> &viewport) override;
    void SetTransform(NamcoWorksApi::Math::Transform &transform) override;
    void SetColor(int red, int green, int blue, int alpha) override;
    bool SetDepthFunc(System::Rendering::DepthFunc_t func) override;
    bool SetDepthWrite(bool write) override;
    bool SetBlendFunc(System::Rendering::BlendFunc_t source, System::Rendering::BlendFunc_t destination) override;
    bool SetCulling(System::Rendering::Culling_t culling) override;
    bool EnableScissorTest(bool enable) override;
    void DrawPrimitives(System::Rendering::PrimitiveType_t type, int count, const void *indices) override;
    void DrawLine(const NamcoWorksApi::Math::Vector3 &from, const NamcoWorksApi::Math::Vector3 &to) override;
    void SetPointSize(const float &size) override;
    bool SetAlphaRef(const float &reference) override;
    void SetTextureCombiner(const unsigned int &unit, System::Rendering::TextureCombiners_t combiner) override;
    bool SetColorMask(bool red, bool green, bool blue, bool alpha) override;
    bool EnableStencil(bool enable) override;
    bool SetStencilFunc(System::Rendering::StencilFunc_t func, int reference) override;
    bool SetStencilOp(System::Rendering::StencilOp_t fail, System::Rendering::StencilOp_t zFail, System::Rendering::StencilOp_t zPass) override;
    void CompileVertexData(long long &handle, bool raster) override;
    void BindCompiledVertexData(const long long &handle) override;
    void DeleteCompiledVertexData(const long long &handle) override;
    bool SetMatrixMode(System::Rendering::MatrixMode_t mode) override;
    bool EnableVertexAttribArray(System::Rendering::VertexAttribArray_t array, bool enable, bool force) override;
    int SetScissorRect(int x, int y, int width, int height) override;
    bool EnableMatrixPalette(bool enable) override;
    int GetMaxPaletteMatrices() override;
    int CopyPixelsToTexture(int x, int y, int width, int height, System::Importers::ImageData *&image) override;
    void SetDepthRange(const float &zNear, const float &zFar) override;
    virtual bool DaemonRunCommand(NamcoWorksApi::Types::String &command);   // 0x2b8: a new virtual, not the daemon's

    void SetupDefaultStates();
    void SetupStateVariables();
    void SetActiveTextureUnit(const int &unit);
    bool SetTextureMatrix(const int &unit, NamcoWorksApi::Math::Matrix &matrix);
    void FillRect(int x, int y, int width, int height);
};

} } }
