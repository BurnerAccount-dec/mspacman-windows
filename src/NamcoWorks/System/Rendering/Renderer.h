// NamcoWorks::System::Rendering::Renderer (libfmk.so, arm64): the renderer module. It keeps the drawing state and
// batches the 2D "raster" drawing; a backend (DefaultRendererOpenGL11) does the drawing itself.
#pragma once
#include "NamcoWorks/System/Kernel/Kernel.h"
#include "NamcoWorks/System/Rendering/VertexFormat.h"
#include "NamcoWorksApi/Math/Transform.h"
#include "NamcoWorksApi/Types/Color.h"
#include "NamcoWorksApi/Types/Rect.h"
#include "NamcoWorksApi/Types/Array.h"
#include "NamcoWorksApi/Types/String.h"

namespace NamcoWorks { namespace System {
namespace Importers { class ImageData; }
namespace Rendering {

class RenderContext;
class ShaderProgram;

// The numbers are the game's; the backend turns them into OpenGL values
enum PrimitiveType_t { PRIMITIVE_TRIANGLES = 0, PRIMITIVE_TRIANGLE_STRIP = 3 };
enum BlendFunc_t { BLEND_NONE = 1, BLEND_DEFAULT = 2 };
enum DepthFunc_t { DEPTH_FUNC_NOT_SET = -1 };
enum Culling_t { CULLING_0 = 0 };
enum StencilFunc_t { STENCIL_FUNC_0 = 0 };
enum StencilOp_t { STENCIL_OP_0 = 0 };
enum MatrixMode_t { MATRIX_MODE_0 = 0 };
enum VertexAttribArray_t { VERTEX_ATTRIB_0 = 0 };
enum TextureCombiners_t { TEXTURE_COMBINER_0 = 0 };
enum TextureWrapping_t { TEXTURE_WRAPPING_0 = 0 };
enum TextureFiltering_t { TEXTURE_FILTERING_0 = 0 };
enum RenderMode_t { RENDER_MODE_NONE = 0, RENDER_MODE_SOLID = 1 };    // bit 0: draw
enum RasterFillMode_t { RASTER_FILL_PLAIN = 0, RASTER_FILL_GRADIENT = 1 };

class Renderer : public Kernel::KernelModule
{
public:
    struct AttribPointer {
        int m_nSize;            // values per vertex
        int m_nType;            // VertexFormat::ElementType_t
        int m_nStride;
        int m_nPad;
        const void *m_pData;
    };

    static Renderer *m_pKernelModuleInst;   // 0x5bd608
    static Reflection::ClassDesc *CD;       // 0x5bd610
    static bool m_bAuto_MipMaps;            // 0x5ba15c: true

    NamcoWorksApi::Types::Array<NamcoWorksApi::Types::nwRectT<int>> m_ClipStack;         // 0x040
    NamcoWorksApi::Types::Array<NamcoWorksApi::Math::Transform> m_TransformStack;       // 0x070
    NamcoWorksApi::Types::Array<NamcoWorksApi::Math::Transform> m_ProjectionStack;      // 0x0a0
    NamcoWorksApi::Types::Array<long long> m_ColorStack;                                // 0x0d0
    NamcoWorksApi::Types::Array<NamcoWorksApi::Types::nwRectT<int>> m_ViewportStack;     // 0x100
    NamcoWorksApi::Types::Array<int> m_RasterPosStack;                                  // 0x130
    NamcoWorksApi::Types::Array<float> m_RasterScaleStack;                              // 0x160
    NamcoWorksApi::Types::Array<float> m_RasterTexScaleStack;                           // 0x190
    NamcoWorksApi::Types::Array<float> m_RasterAngleStack;                              // 0x1c0
    NamcoWorksApi::Types::String m_sDriverName;                                         // 0x1f0
    int m_iDepthFunc;                       // 0x224: -1 until set
    bool m_bDepthWrite;                     // 0x228
    float m_fDepthNear, m_fDepthFar;        // 0x22c
    int m_iBlendSrc, m_iBlendDst;           // 0x234
    int m_iCulling;                         // 0x23c
    bool m_bScissorTest;                    // 0x240
    bool m_bStencil;                        // 0x241
    int m_iStencilFunc;                     // 0x244
    int m_iStencilFail, m_iStencilZFail, m_iStencilZPass;   // 0x248
    int m_iStencilRef;                      // 0x254
    bool m_bDrawTexClip;                    // 0x258: true
    bool m_bHardwareRasterClipping;         // 0x259: true; clipping uses the scissor test
    float m_fPointSize;                     // 0x25c: 1
    NamcoWorksApi::Types::nwRectT<int> m_Clip;          // 0x260
    NamcoWorksApi::Types::nwRectT<int> m_Viewport;      // 0x270
    NamcoWorksApi::Math::Transform m_Projection;        // 0x280
    NamcoWorksApi::Math::Transform m_Transform;         // 0x2d4
    NamcoWorksApi::Types::Color m_Color;                // 0x328
    NamcoWorksApi::Types::Color m_ColorModulate;        // 0x32c: multiplied into the raster colours
    int m_iMatrixMode;                                  // 0x330
    bool m_bVertexAttribEnabled[20];                    // 0x334
    Importers::ImageData *m_pTextures[4];               // 0x348: the bound texture of each unit
    NamcoWorksApi::Math::Matrix m_TextureMatrices[4];   // 0x368
    NamcoWorksApi::Types::Array<Importers::ImageData *> m_UpdateTextures;   // 0x478
    int m_iRasterX, m_iRasterY;             // 0x4a8: added to everything drawn in raster mode
    float m_fRasterScaleX, m_fRasterScaleY; // 0x4b0
    float m_fRasterTexScaleU, m_fRasterTexScaleV;   // 0x4b8
    bool m_bRasterScaled;                   // 0x4c0: the scale is not 1
    float m_fRasterAngle;                   // 0x4c4: degrees
    int m_iRenderMode;                      // 0x4c8: 1
    NamcoWorksApi::Types::Color m_WireframeColor;       // 0x4cc: green
    Importers::ImageData *m_pDefaultTexture;            // 0x4d0: 4x4 white
    NamcoWorksApi::Types::Array<VertexFormat::VT_V2FC4BT2F> m_RasterVertices;   // 0x4d8
    NamcoWorksApi::Types::Array<unsigned short> m_RasterIndices;                // 0x508
    int m_iRasterPrimitiveType;             // 0x538
    int m_iRasterFillMode;                  // 0x53c
    NamcoWorksApi::Types::Color m_GradientColors[4];    // 0x540: top left, top right, bottom right, bottom left
    NamcoWorksApi::Types::nwRectT<int> m_GradientRect;  // 0x550
    AttribPointer m_PositionPointer;        // 0x560
    AttribPointer m_TexCoordPointers[4];    // 0x578
    AttribPointer m_ColorPointer;           // 0x5d8
    AttribPointer m_NormalPointer;          // 0x5f0
    AttribPointer m_WeightPointer;          // 0x608
    AttribPointer m_MatrixIndexPointer;     // 0x620
    void *m_pVertexData;                    // 0x638
    int m_iVertexFormat;                    // 0x640
    unsigned int m_nVertexBuffer;           // 0x644
    int m_nVertexCount;                     // 0x648
    void *m_pIndexData;                     // 0x650
    int m_nIndexCount;                      // 0x658
    const void *m_pLastIndices;             // 0x660
    int m_nLastCount;                       // 0x668
    ShaderProgram *m_pShaderProgram;        // 0x670
    Reflection::nwObject *m_pShaderTub;     // 0x678
    int m_nMaxTextureUnits;                 // 0x680: the driver's texture units, read by the backend
    float m_fAlphaRef;                      // 0x684
    bool m_bMatrixPalette;                  // 0x688
    RenderContext *m_pCurrentContext;       // 0x690
    RenderContext *m_pDefaultContext;       // 0x698

    Renderer();
    ~Renderer() override;
    Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(Reflection::ClassDesc *desc) override;
    NamcoWorksApi::Types::String GetDescription() override;
    int Start() override;
    int Stop() override;
    int OnTick(long long ticks) override;

    virtual void SetPositionPointer(int size, VertexFormat::ElementType_t type, int stride, const void *data);                  // 0x0b8
    virtual void SetTexCoordPointer(unsigned int unit, int size, VertexFormat::ElementType_t type, int stride, const void *data);// 0x0c0
    virtual void SetColorPointer(int size, int stride, const void *data);       // 0x0c8
    virtual void SetNormalPointer(int stride, int size, const void *data);      // 0x0d0
    virtual void SetWeightPointer(int size, int stride, const void *data);      // 0x0d8
    virtual void SetMatrixIndexPointer(int size, int stride, const void *data); // 0x0e0
    virtual void FlushRasterPrimitives();                                       // 0x0e8
    virtual RenderContext *CreateDefaultRenderContext();                        // 0x0f0
    virtual void DestroyDefaultRenderContext();                                 // 0x0f8
    virtual void BeginFrame() = 0;                                              // 0x100
    virtual void EndFrame();                                                    // 0x108
    virtual void Clear() = 0;                                                   // 0x110
    virtual void Clear(int red, int green, int blue) = 0;                       // 0x118
    virtual void ClearDepth();                                                  // 0x120
    virtual unsigned int CreateTexture(Importers::ImageData *image) = 0;        // 0x128: the texture's GL name
    virtual void DestroyTexture(Importers::ImageData *image) = 0;               // 0x130
    virtual void UpdateTexture(Importers::ImageData *image, bool force);        // 0x138
    virtual void RemoveUpdateTexture(Importers::ImageData *image);              // 0x140
    virtual void SetTexture(const int &unit, Importers::ImageData *image) = 0;  // 0x148
    virtual bool SetTextureMatrix(const int &unit, const NamcoWorksApi::Math::Matrix &matrix);  // 0x150
    virtual NamcoWorksApi::Math::Matrix *GetTextureMatrix(const int &unit);     // 0x158
    virtual void SetTextureWrapping(TextureWrapping_t wrapping);                // 0x160
    virtual void SetTextureFiltering(TextureFiltering_t filtering);             // 0x168
    virtual bool IsETC1Supported();                                             // 0x170
    virtual void SetProjectionMatrix(NamcoWorksApi::Math::Transform &projection);   // 0x178
    virtual void SetViewport(const NamcoWorksApi::Types::nwRectT<int> &viewport);   // 0x180
    virtual void SetTransform(NamcoWorksApi::Math::Transform &transform);       // 0x188
    virtual void SetColor(int red, int green, int blue, int alpha);             // 0x190
    virtual void SetColorModulate(int red, int green, int blue, int alpha);     // 0x198
    virtual bool SetDepthFunc(DepthFunc_t func);                                // 0x1a0
    virtual bool SetDepthWrite(bool write);                                     // 0x1a8
    virtual bool SetBlendFunc(BlendFunc_t source, BlendFunc_t destination);     // 0x1b0
    virtual bool SetCulling(Culling_t culling);                                 // 0x1b8
    virtual bool EnableScissorTest(bool enable);                                // 0x1c0
    virtual bool IsScissorTestEnabled();                                        // 0x1c8
    virtual void SetTangentSpacePointers(void *data);                           // 0x1d0
    virtual void DrawPrimitives(PrimitiveType_t type, int count, const void *indices);  // 0x1d8
    virtual void DrawLine(const NamcoWorksApi::Math::Vector3 &from, const NamcoWorksApi::Math::Vector3 &to) = 0;  // 0x1e0
    virtual bool SetShaderProgram(ShaderProgram *program);                      // 0x1e8
    virtual ShaderProgram *GetShaderProgram();                                  // 0x1f0
    virtual void SetMatrixPalette(NamcoWorksApi::Types::Array<NamcoWorksApi::Math::Transform> &palette);  // 0x1f8
    virtual void SetMatrixPalette(NamcoWorksApi::Math::Transform *palette, int count);  // 0x200
    virtual void SetPointSize(const float &size);                               // 0x208
    virtual float GetPointSize();                                               // 0x210
    virtual bool SetAlphaRef(const float &reference);                           // 0x218
    virtual void SetTextureCombiner(const unsigned int &unit, TextureCombiners_t combiner);  // 0x220
    virtual bool SetColorMask(bool red, bool green, bool blue, bool alpha);     // 0x228
    virtual bool EnableStencil(bool enable);                                    // 0x230
    virtual bool SetStencilFunc(StencilFunc_t func, int reference);             // 0x238
    virtual bool SetStencilOp(StencilOp_t fail, StencilOp_t zFail, StencilOp_t zPass);  // 0x240
    virtual void CompileVertexData(long long &handle, bool keepData);           // 0x248
    virtual void BindCompiledVertexData(const long long &handle);               // 0x250
    virtual void DeleteCompiledVertexData(const long long &handle);             // 0x258
    virtual bool SetMatrixMode(MatrixMode_t mode);                              // 0x260
    virtual bool EnableVertexAttribArray(VertexAttribArray_t array, bool enable, bool force);  // 0x268
    virtual int SetScissorRect(int x, int y, int width, int height);            // 0x270
    virtual bool EnableMatrixPalette(bool enable);                              // 0x278
    virtual int GetMaxPaletteMatrices();                                        // 0x280
    virtual int CopyPixelsToTexture(int x, int y, int width, int height, Importers::ImageData *&image);  // 0x288
    virtual void SetCurrentRenderContext(RenderContext *context);               // 0x290
    virtual RenderContext *GetCurrentRenderContext();                           // 0x298
    virtual RenderContext *GetDefaultRenderContext();                           // 0x2a0
    virtual void SetDepthRange(const float &zNear, const float &zFar);          // 0x2a8
    virtual void GenerateMipmap(Importers::ImageData *image);                   // 0x2b0

    void Fence();
    void SetupDefaultTexture();
    NamcoWorksApi::Types::String GetDriverName();
    void MultTransform(NamcoWorksApi::Math::Transform &transform);
    NamcoWorksApi::Math::Transform *GetTransform();
    NamcoWorksApi::Math::Transform *GetProjectionMatrix();
    void PushTransform();
    void PopTransform();
    void PushProjectionMatrix();
    void PopProjectionMatrix();
    void SetColor(const NamcoWorksApi::Types::Color &color);
    void SetColorModulate(const NamcoWorksApi::Types::Color &color);
    void PushColor();
    void PopColor();
    void SetWireframeColor(NamcoWorksApi::Types::Color &color);
    void SetRenderMode(RenderMode_t mode);
    RenderMode_t GetRenderMode();
    void SetVertexData(unsigned int buffer, void *data, int format, const int &count);
    void SetIndexData(void *data, int count);
    void GetViewport(NamcoWorksApi::Types::nwRectT<int> &viewport);
    void PushViewport();
    void PopViewport();
    NamcoWorksApi::Types::nwRectT<int> SetClip(int x, int y, int width, int height, bool keep);
    void SetDefaultClip();
    void SetNoClip();
    void PushClipState();
    void PopClipState();
    void SetScissorRect(NamcoWorksApi::Types::nwRectT<int> &rect);
    void SetScissorRectFromClip();
    bool IsOnScreen(int x, int y, int width, int height);
    void EnableDrawTexClip(bool enable);
    void UseHardwareRasterClipping(bool use);
    void AttachShaderTub(Reflection::nwObject *tub);
    Reflection::nwObject *GetAttachedShaderTub();
    NamcoWorksApi::Math::Vector2 GetDepthRange();
    static void SetAutoMipMaps(bool enable);

    // raster (2D) drawing
    void SetRasterPos(int x, int y);
    void OffsetRasterPos(int dx, int dy);
    void GetRasterPos(int &x, int &y);
    void PushRasterPos();
    void PopRasterPos();
    void SetRasterScale(float sx, float sy);
    void GetRasterScale(float &sx, float &sy);
    void PushRasterScale();
    void PopRasterScale();
    void SetRasterTexScale(float su, float sv);
    void MultRasterTexScale(float su, float sv);
    void GetRasterTexScale(float &su, float &sv);
    void PushRasterTexScale();
    void PopRasterTexScale();
    void SetRasterAngle(const float &angle);
    float GetRasterAngle();
    void PushRasterAngle();
    void PopRasterAngle();
    void TransformByAngle(float *point, float *result);
    void SetRasterPrimitivesType(PrimitiveType_t type);
    PrimitiveType_t GetRasterPrimitivesType();
    void SetRasterFillMode(RasterFillMode_t mode);
    void SetRasterGradientColors(const NamcoWorksApi::Types::Color &topLeft, const NamcoWorksApi::Types::Color &topRight,
                                 const NamcoWorksApi::Types::Color &bottomRight, const NamcoWorksApi::Types::Color &bottomLeft);
    void SetRasterGradientRect(int x, int y, int width, int height);
    void SetRasterGradientRect(const NamcoWorksApi::Types::nwRectT<int> &rect);
    void SetRasterBlendFunc(BlendFunc_t func);
    void SetRasterBlendFuncDefault();
    void SetRasterBlendFuncNone();
    void ApplyFillGradient(VertexFormat::VT_V2FC4BT2F *vertices, int count);
    void UploadRasterPoints(VertexFormat::VT_V2FC4BT2F *vertices, const int &count, unsigned short *indices, const int &indexCount);
    void DrawTexi(int x, int y, int width, int height, int u, int v, int texWidth, int texHeight, int flip, int offset);
    void FillRect(int x, int y, int width, int height);
    void FillRect(NamcoWorksApi::Types::nwRectT<int> rect);
    void DrawRect(int x, int y, int width, int height);
};

} } }
