#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorks/System/Rendering/RenderContext.h"
#include "NamcoWorks/System/Rendering/ShaderProgram.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorks/System/Kernel/Root.h"
#include "NamcoWorks/System/Events/EventDispatcher.h"
#include "NamcoWorks/System/Resources/ResourceManager.h"
#include "NamcoWorks/System/Resources/ResourceItem.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Importers/Font.h"
#include "NamcoWorks/System/Instruments/Profiler.h"
#include "NamcoWorks/System/Configuration/DeviceProfile.h"
#include <cmath>
#include <climits>
#include <cstring>

namespace NamcoWorks { namespace System { namespace Rendering {

using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::nwRectT;
using NamcoWorksApi::Types::Array;
using NamcoWorksApi::Math::Matrix;
using NamcoWorksApi::Math::Transform;
using NamcoWorksApi::Math::Vector2;
using NamcoWorksApi::Math::Vector3;

Renderer *Renderer::m_pKernelModuleInst;
Reflection::ClassDesc *Renderer::CD;
bool Renderer::m_bAuto_MipMaps = true;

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

// 0x406178
Renderer::Renderer()
{
    m_iDepthFunc = 0;
    m_bDepthWrite = false;
    m_fDepthNear = 0.0f;
    m_fDepthFar = 0.0f;
    m_iBlendSrc = 0;
    m_iBlendDst = 0;
    m_iCulling = 0;
    m_bScissorTest = false;
    m_bStencil = false;
    m_iStencilFunc = 0;
    m_iStencilFail = 0;
    m_iStencilZFail = 0;
    m_iStencilZPass = 0;
    m_iStencilRef = 0;
    m_bDrawTexClip = false;
    m_bHardwareRasterClipping = false;
    m_fPointSize = 0.0f;
    m_Clip = nwRectT<int>();
    m_Viewport = nwRectT<int>();
    m_iMatrixMode = 0;
    for (int i = 0; i < 20; i++)
        m_bVertexAttribEnabled[i] = false;
    m_PositionPointer = AttribPointer();
    for (int i = 0; i < 4; i++)
        m_TexCoordPointers[i] = AttribPointer();
    m_ColorPointer = AttribPointer();
    m_NormalPointer = AttribPointer();
    m_WeightPointer = AttribPointer();
    m_MatrixIndexPointer = AttribPointer();
    m_GradientRect = nwRectT<int>();
    m_pVertexData = nullptr;
    m_iVertexFormat = 0;
    m_nVertexBuffer = 0;
    m_nVertexCount = 0;
    m_pIndexData = nullptr;
    m_nIndexCount = 0;
    m_pLastIndices = nullptr;
    m_nLastCount = 0;
    m_pDefaultTexture = nullptr;
    m_pCurrentContext = nullptr;
    m_pDefaultContext = nullptr;
    m_pKernelModuleInst = this;
    m_Transform.SetIdentityValues();
    m_iRasterX = 0;
    m_iRasterY = 0;
    m_bRasterScaled = false;
    m_iRenderMode = RENDER_MODE_SOLID;
    m_iRasterPrimitiveType = PRIMITIVE_TRIANGLES;
    m_PositionPointer.m_pData = nullptr;
    m_fRasterScaleX = 1.0f;
    m_fRasterScaleY = 1.0f;
    m_fRasterTexScaleU = 1.0f;
    m_fRasterTexScaleV = 1.0f;
    for (int i = 0; i < 4; i++) {
        m_TexCoordPointers[i].m_pData = nullptr;
        m_TextureMatrices[i].SetIdentityValues();
        m_pTextures[i] = nullptr;
    }
    m_iDepthFunc = DEPTH_FUNC_NOT_SET;
    m_ColorPointer.m_pData = nullptr;
    m_NormalPointer.m_pData = nullptr;
    m_bDrawTexClip = true;
    m_pVertexData = nullptr;
    m_nVertexBuffer = 0;
    m_iBlendSrc = 0;
    m_iBlendDst = 0;
    m_bDepthWrite = false;
    m_iCulling = 0;
    m_bScissorTest = false;
    m_pShaderProgram = nullptr;
    m_iRasterFillMode = RASTER_FILL_PLAIN;
    m_pShaderTub = nullptr;
    m_fAlphaRef = 0.0f;
    m_fRasterAngle = 0.0f;
    m_fPointSize = 1.0f;
    m_WireframeColor = Color::GREEN;
    m_iMatrixMode = 0;
    m_bMatrixPalette = false;
    VertexFormat::InitFormatsData();
    m_iStencilFunc = 0;
    m_iStencilFail = 0;
    m_iStencilZFail = 0;
    m_iStencilZPass = 0;
    m_iStencilRef = 0;
    m_bHardwareRasterClipping = true;
}

// 0x4065a8
Renderer::~Renderer()
{
    m_pKernelModuleInst = nullptr;
}

// 0x2b3108
Reflection::ClassDesc *Renderer::GetCD()
{
    return CD;
}

// 0x360b44
bool Renderer::IsKindOf(char *name)
{
    return IsKindOf(Reflection::ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x358ef8
bool Renderer::IsKindOf(Reflection::ClassDesc *desc)
{
    return Reflection::ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x32a2c8
String Renderer::GetDescription()
{
    return String("Abstract Renderer");
}

// 0x3889f0
int Renderer::Start()
{
    SetupDefaultTexture();
    return 0;
}

// 0x2b8934
int Renderer::Stop()
{
    if (m_pDefaultTexture != nullptr) {
        delete m_pDefaultTexture;
        m_pDefaultTexture = nullptr;
    }
    return 0;
}

// 0x3886b8: textures follow the resource manager: made when an image is loaded, again after the context is lost (6),
// and destroyed when it is unloaded (2); a TrueType font makes its glyphs again after the context is lost
int Renderer::OnTick(long long)
{
    Events::GenericEvent *event = Kernel::Root::Events()->GetFirstEvent(Resources::ResourceManagerEvent::CD);
    while (event != nullptr) {
        Resources::ResourceItem *item = (Resources::ResourceItem *)event->m_pParam1;
        if (item != nullptr) {
            bool isImage = item->m_pData->IsKindOf(Importers::ImageData::CD);
            Importers::ImageData *image = (Importers::ImageData *)item->m_pData;
            int type = ((Resources::ResourceManagerEvent *)event)->m_iType;
            if (isImage) {
                if ((type & ~2) == 1 || type == 6) {
                    if (image->m_pData == nullptr)
                        item->m_bUnloadable = false;
                    else if (type == 6)
                        image->ClearTexDataWithoutTextureDestroy();
                    else
                        DestroyTexture(image);
                    if (image->m_pPixels == nullptr)
                        item->ImportAgain();
                    CreateTexture(image);
                } else if (type == 2) {
                    DestroyTexture(image);
                    item->m_bUnloadable = true;
                }
            } else if (item->m_pData->IsKindOf(Importers::FontTtf::CD) && type == 6) {
                ((Importers::FontTtf *)item->m_pData)->ReLoadFontOnContexDestroyed();
            }
        }
        event = Kernel::Root::Events()->GetNextEvent(event, Resources::ResourceManagerEvent::CD);
    }
    return 0;
}

// 0x2b878c
void Renderer::SetPositionPointer(int size, VertexFormat::ElementType_t type, int stride, const void *data)
{
    m_PositionPointer.m_nSize = size;
    m_PositionPointer.m_nType = type;
    m_PositionPointer.m_nStride = stride;
    m_PositionPointer.m_pData = data;
}

// 0x2b87a0
void Renderer::SetTexCoordPointer(unsigned int unit, int size, VertexFormat::ElementType_t type, int stride, const void *data)
{
    m_TexCoordPointers[unit].m_nSize = size;
    m_TexCoordPointers[unit].m_nType = type;
    m_TexCoordPointers[unit].m_nStride = stride;
    m_TexCoordPointers[unit].m_pData = data;
}

// 0x2b87c0: always unsigned bytes
void Renderer::SetColorPointer(int size, int stride, const void *data)
{
    m_ColorPointer.m_nSize = size;
    m_ColorPointer.m_nStride = stride;
    m_ColorPointer.m_nType = VertexFormat::ELEMENT_UNSIGNED_BYTE;
    m_ColorPointer.m_pData = data;
}

// 0x2b87d8: always floats
void Renderer::SetNormalPointer(int size, int stride, const void *data)
{
    m_NormalPointer.m_nSize = size;
    m_NormalPointer.m_nType = VertexFormat::ELEMENT_FLOAT;
    m_NormalPointer.m_nStride = stride;
    m_NormalPointer.m_pData = data;
}

// 0x2b87ec: always floats
void Renderer::SetWeightPointer(int size, int stride, const void *data)
{
    m_WeightPointer.m_nSize = size;
    m_WeightPointer.m_nType = VertexFormat::ELEMENT_FLOAT;
    m_WeightPointer.m_nStride = stride;
    m_WeightPointer.m_pData = data;
}

// 0x2b8800: always unsigned bytes
void Renderer::SetMatrixIndexPointer(int size, int stride, const void *data)
{
    m_MatrixIndexPointer.m_nSize = size;
    m_MatrixIndexPointer.m_nStride = stride;
    m_MatrixIndexPointer.m_nType = VertexFormat::ELEMENT_UNSIGNED_BYTE;
    m_MatrixIndexPointer.m_pData = data;
}

// 0x415538: draws the batched raster triangles with an identity transform, then empties the batch
void Renderer::FlushRasterPrimitives()
{
    if (m_RasterVertices.m_nCount == 0)
        return;
    int indexCount = m_RasterIndices.m_nCount;
    if (indexCount == 0)
        return;
    EnableMatrixPalette(false);
    SetMatrixMode((MatrixMode_t)0);
    PushTransform();
    Transform identity;
    SetTransform(identity);
    int renderMode = m_iRenderMode;
    m_iRenderMode = RENDER_MODE_SOLID;
    int vertexCount = m_RasterVertices.m_nCount;
    SetVertexData(0, &m_RasterVertices[0], VertexFormat::FORMAT_V2FC4BT2F, vertexCount);
    SetIndexData(&m_RasterIndices[0], indexCount);
    DrawPrimitives((PrimitiveType_t)m_iRasterPrimitiveType, indexCount, &m_RasterIndices[0]);
    m_RasterVertices.Resize(0);
    m_RasterIndices.Resize(0);
    m_iRenderMode = renderMode;
    PopTransform();
}

// 0x2b8bd4
RenderContext *Renderer::CreateDefaultRenderContext()
{
    return nullptr;
}

// 0x2b8bdc
void Renderer::DestroyDefaultRenderContext()
{
}

// 0x2b8c30
void Renderer::EndFrame()
{
}

// 0x2b88e0
void Renderer::ClearDepth()
{
}

// 0x2b8c20
void Renderer::UpdateTexture(Importers::ImageData *, bool)
{
}

// 0x2b8c24
void Renderer::RemoveUpdateTexture(Importers::ImageData *)
{
}

// 0x2cee80: false when both are the identity
bool Renderer::SetTextureMatrix(const int &unit, const Matrix &matrix)
{
    if (matrix.IsIdentity() && m_TextureMatrices[unit].IsIdentity())
        return false;
    m_TextureMatrices[unit] = matrix;
    return true;
}

// 0x2b8a40
Matrix *Renderer::GetTextureMatrix(const int &unit)
{
    return &m_TextureMatrices[unit];
}

// 0x2b8c10
void Renderer::SetTextureWrapping(TextureWrapping_t)
{
}

// 0x2b8c14
void Renderer::SetTextureFiltering(TextureFiltering_t)
{
}

// 0x2b8c18
bool Renderer::IsETC1Supported()
{
    return false;
}

// 0x2d1070: only the matrix is copied
void Renderer::SetProjectionMatrix(Transform &projection)
{
    m_Projection = projection;
}

// 0x319104
void Renderer::SetViewport(const nwRectT<int> &viewport)
{
    m_Viewport.Set(viewport);
}

// 0x2d1044: only the matrix is copied
void Renderer::SetTransform(Transform &transform)
{
    m_Transform = transform;
}

// 0x2d72a4: each value cut to its low byte
void Renderer::SetColor(int red, int green, int blue, int alpha)
{
    unsigned char r = (unsigned char)red, g = (unsigned char)green, b = (unsigned char)blue, a = (unsigned char)alpha;
    m_Color = Color(r, g, b, a);
}

// 0x2d7300
void Renderer::SetColorModulate(int red, int green, int blue, int alpha)
{
    unsigned char r = (unsigned char)red, g = (unsigned char)green, b = (unsigned char)blue, a = (unsigned char)alpha;
    m_ColorModulate = Color(r, g, b, a);
}

// 0x2b881c: true when it changed
bool Renderer::SetDepthFunc(DepthFunc_t func)
{
    int old = m_iDepthFunc;
    if (func != old)
        m_iDepthFunc = func;
    return func != old;
}

// 0x2b883c
bool Renderer::SetDepthWrite(bool write)
{
    bool old = m_bDepthWrite;
    if (old != write)
        m_bDepthWrite = write;
    return old != write;
}

// 0x2b8860
bool Renderer::SetBlendFunc(BlendFunc_t source, BlendFunc_t destination)
{
    if (source == m_iBlendSrc && destination == m_iBlendDst)
        return false;
    m_iBlendSrc = source;
    m_iBlendDst = destination;
    return true;
}

// 0x2b8890
bool Renderer::SetCulling(Culling_t culling)
{
    int old = m_iCulling;
    if (culling != old)
        m_iCulling = culling;
    return culling != old;
}

// 0x2b88b0
bool Renderer::EnableScissorTest(bool enable)
{
    bool old = m_bScissorTest;
    if (old != enable)
        m_bScissorTest = enable;
    return old != enable;
}

// 0x2b88d4
bool Renderer::IsScissorTestEnabled()
{
    return m_bScissorTest;
}

// 0x2b8818
void Renderer::SetTangentSpacePointers(void *)
{
}

// 0x2fdfe4: only counts for the profiler (in solid render mode); the backend draws
void Renderer::DrawPrimitives(PrimitiveType_t type, int count, const void *indices)
{
    if ((m_iRenderMode & 1) == 0)
        return;
    m_pLastIndices = indices;
    m_nLastCount = count;
    Instruments::Profiler *profiler = Instruments::Profiler::m_pKernelModuleInst;
    if (profiler == nullptr)
        return;
    if (type == PRIMITIVE_TRIANGLES)
        profiler->IncreaseTriangleCount((long long)(count / 3));
    else if (type == PRIMITIVE_TRIANGLE_STRIP)
        profiler->IncreaseTriangleCount((long long)(count - 2));
    profiler->IncreaseDrawPrimitiveCount(1);
}

// 0x2b88e4: the program is made current when it changes
bool Renderer::SetShaderProgram(ShaderProgram *program)
{
    if (program == m_pShaderProgram)
        return false;
    m_pShaderProgram = program;
    if (program != nullptr)
        program->UseProgram();
    return true;
}

// 0x2b892c
ShaderProgram *Renderer::GetShaderProgram()
{
    return m_pShaderProgram;
}

// 0x2b8acc: each matrix goes in through matrix mode 3 + its index
void Renderer::SetMatrixPalette(Array<Transform> &palette)
{
    int count = palette.m_nCount;
    for (int i = 0; i < count; i++) {
        SetMatrixMode((MatrixMode_t)(i + 3));
        SetTransform(palette[i]);
    }
    SetMatrixMode((MatrixMode_t)0);
}

// 0x2b8b48
void Renderer::SetMatrixPalette(Transform *palette, int count)
{
    for (int i = 0; i < count; i++) {
        SetMatrixMode((MatrixMode_t)(i + 3));
        SetTransform(palette[i]);
    }
    SetMatrixMode((MatrixMode_t)0);
}

// 0x2b896c
void Renderer::SetPointSize(const float &size)
{
    m_fPointSize = size;
}

// 0x2b8978
float Renderer::GetPointSize()
{
    return m_fPointSize;
}

// 0x2b8a1c
bool Renderer::SetAlphaRef(const float &reference)
{
    float value = reference;
    float old = m_fAlphaRef;
    if (value != old)
        m_fAlphaRef = value;
    return value != old;
}

// 0x2b8980
void Renderer::SetTextureCombiner(const unsigned int &, TextureCombiners_t)
{
}

// 0x2b8984: the game returns whatever is in the return register; the port returns false
bool Renderer::SetColorMask(bool, bool, bool, bool)
{
    return false;
}

// 0x2b8988
bool Renderer::EnableStencil(bool enable)
{
    bool old = m_bStencil;
    if (old != enable)
        m_bStencil = enable;
    return old != enable;
}

// 0x2b89ac
bool Renderer::SetStencilFunc(StencilFunc_t func, int reference)
{
    if (func == m_iStencilFunc && reference == m_iStencilRef)
        return false;
    m_iStencilFunc = func;
    m_iStencilRef = reference;
    return true;
}

// 0x2b89dc
bool Renderer::SetStencilOp(StencilOp_t fail, StencilOp_t zFail, StencilOp_t zPass)
{
    if (fail == m_iStencilFail && zFail == m_iStencilZFail && zPass == m_iStencilZPass)
        return false;
    m_iStencilFail = fail;
    m_iStencilZFail = zFail;
    m_iStencilZPass = zPass;
    return true;
}

// 0x2b8c0c
void Renderer::CompileVertexData(long long &, bool)
{
}

// 0x2b8c04
void Renderer::BindCompiledVertexData(const long long &)
{
}

// 0x2b8c08
void Renderer::DeleteCompiledVertexData(const long long &)
{
}

// 0x2b8a54
bool Renderer::SetMatrixMode(MatrixMode_t mode)
{
    int old = m_iMatrixMode;
    if (mode != old)
        m_iMatrixMode = mode;
    return mode != old;
}

// 0x2b8a74: forced, or when it changed
bool Renderer::EnableVertexAttribArray(VertexAttribArray_t array, bool enable, bool force)
{
    if (!force && m_bVertexAttribEnabled[array] == enable)
        return false;
    m_bVertexAttribEnabled[array] = enable;
    return true;
}

// 0x2b88dc: the game returns whatever is in the return register; the port returns 0
int Renderer::SetScissorRect(int, int, int, int)
{
    return 0;
}

// 0x2b8aa8: true when it did NOT change (the other setters return the opposite)
bool Renderer::EnableMatrixPalette(bool enable)
{
    bool old = m_bMatrixPalette;
    if (old != enable)
        m_bMatrixPalette = enable;
    return old == enable;
}

// 0x2b8c28
int Renderer::GetMaxPaletteMatrices()
{
    return 0;
}

// 0x2b8bd0: the game returns whatever is in the return register; the port returns 0
int Renderer::CopyPixelsToTexture(int, int, int, int, Importers::ImageData *&)
{
    return 0;
}

// 0x3191e8: no context means the default one; the clip becomes the context's whole present rectangle
void Renderer::SetCurrentRenderContext(RenderContext *context)
{
    if (context == nullptr)
        context = m_pDefaultContext;
    if (m_pCurrentContext == context)
        return;
    m_pCurrentContext = context;
    context->SetActive();
    m_Clip.Set(*m_pCurrentContext->GetPresentRect());
}

// 0x2b8be0
RenderContext *Renderer::GetCurrentRenderContext()
{
    return m_pCurrentContext;
}

// 0x2b8be8
RenderContext *Renderer::GetDefaultRenderContext()
{
    return m_pDefaultContext;
}

// 0x2b8bf0
void Renderer::SetDepthRange(const float &zNear, const float &zFar)
{
    m_fDepthNear = zNear;
    m_fDepthFar = zFar;
}

// 0x2b3118
void Renderer::GenerateMipmap(Importers::ImageData *)
{
}

// 0x2c1980
void Renderer::Fence()
{
    FlushRasterPrimitives();
}

// 0x388920: a 4x4 white texture, unfiltered and without mipmaps
void Renderer::SetupDefaultTexture()
{
    DestroyTexture(m_pDefaultTexture);
    if (m_pDefaultTexture != nullptr) {
        delete m_pDefaultTexture;
        m_pDefaultTexture = nullptr;
    }
    m_pDefaultTexture = new Importers::ImageData();
    m_pDefaultTexture->m_iWidth = 4;
    m_pDefaultTexture->m_iHeight = 4;
    m_pDefaultTexture->Fill(Color::WHITE);
    m_pDefaultTexture->m_nMinFiltering = 0;
    m_pDefaultTexture->m_nMagFiltering = 0;
    CreateTexture(m_pDefaultTexture);
}

// 0x32f59c
String Renderer::GetDriverName()
{
    return String(m_sDriverName);
}

// 0x30c2a0: transform * current
void Renderer::MultTransform(Transform &transform)
{
    Matrix::Multiply(transform, m_Transform, m_Transform);
    SetTransform(m_Transform);
}

// 0x30cdf4
Transform *Renderer::GetTransform()
{
    return &m_Transform;
}

// 0x30c940
Transform *Renderer::GetProjectionMatrix()
{
    return &m_Projection;
}

// 0x3be5dc
void Renderer::PushTransform()
{
    m_TransformStack.Add(m_Transform);
}

// 0x3cd2a0
void Renderer::PopTransform()
{
    Transform transform(m_TransformStack[m_TransformStack.m_nCount - 1]);
    if (m_TransformStack.m_nCount > 0)
        m_TransformStack.Resize((unsigned int)(m_TransformStack.m_nCount - 1));
    SetTransform(transform);
}

// 0x3be9dc
void Renderer::PushProjectionMatrix()
{
    m_ProjectionStack.Add(m_Projection);
}

// 0x3c28fc
void Renderer::PopProjectionMatrix()
{
    Transform projection(m_ProjectionStack[m_ProjectionStack.m_nCount - 1]);
    if (m_ProjectionStack.m_nCount > 0)
        m_ProjectionStack.Resize((unsigned int)(m_ProjectionStack.m_nCount - 1));
    SetProjectionMatrix(projection);
}

// 0x30c2e8
void Renderer::SetColor(const Color &color)
{
    m_Color = color;
}

// 0x30c3d4
void Renderer::SetColorModulate(const Color &color)
{
    m_ColorModulate = color;
}

// 0x342730: the colour's four bytes, kept in a 64-bit slot
void Renderer::PushColor()
{
    unsigned int bytes;
    memcpy(&bytes, &m_Color, 4);
    long long slot = (long long)bytes;
    m_ColorStack.Add(slot);
}

// 0x3425a8
void Renderer::PopColor()
{
    int last = m_ColorStack.m_nCount - 1;
    unsigned int bytes = (unsigned int)m_ColorStack[last];
    if (m_ColorStack.m_nCount > 0)
        m_ColorStack.Resize((unsigned int)last);
    Color color;
    memcpy((void *)&color, &bytes, 4);
    SetColor(color);
}

// 0x30cd38
void Renderer::SetWireframeColor(Color &color)
{
    m_WireframeColor = color;
}

// 0x30c418
void Renderer::SetRenderMode(RenderMode_t mode)
{
    m_iRenderMode = mode;
}

// 0x30c420
RenderMode_t Renderer::GetRenderMode()
{
    return (RenderMode_t)m_iRenderMode;
}

// 0x30c4b0: sets every attribute pointer from the format's tables; no data does nothing
void Renderer::SetVertexData(unsigned int buffer, void *data, int format, const int &count)
{
    if (data == nullptr)
        return;
    m_pVertexData = data;
    m_iVertexFormat = format;
    m_nVertexBuffer = buffer;
    m_nVertexCount = count;
    const int *sizes = VertexFormat::__component_sizes[format];
    const int *types = VertexFormat::__component_types[format];
    const int *offsets = VertexFormat::__component_offsets[format];
    int stride = VertexFormat::__struct_sizes[format];
    char *bytes = (char *)data;
    SetPositionPointer(sizes[VertexFormat::COMPONENT_POSITION], (VertexFormat::ElementType_t)types[VertexFormat::COMPONENT_POSITION],
                       stride, bytes + offsets[VertexFormat::COMPONENT_POSITION]);
    SetColorPointer(sizes[VertexFormat::COMPONENT_COLOR], stride, bytes + offsets[VertexFormat::COMPONENT_COLOR]);
    for (unsigned int unit = 0; unit < 4; unit++) {
        int component = VertexFormat::COMPONENT_TEXCOORD0 + (int)unit;
        SetTexCoordPointer(unit, sizes[component], (VertexFormat::ElementType_t)types[component], stride, bytes + offsets[component]);
    }
    SetNormalPointer(sizes[VertexFormat::COMPONENT_NORMAL], stride, bytes + offsets[VertexFormat::COMPONENT_NORMAL]);
    SetWeightPointer(sizes[VertexFormat::COMPONENT_WEIGHT], stride, bytes + offsets[VertexFormat::COMPONENT_WEIGHT]);
    SetMatrixIndexPointer(sizes[VertexFormat::COMPONENT_MATRIX_INDEX], stride, bytes + offsets[VertexFormat::COMPONENT_MATRIX_INDEX]);
}

// 0x30c678
void Renderer::SetIndexData(void *data, int count)
{
    m_pIndexData = data;
    m_nIndexCount = count;
}

// 0x3191d8
void Renderer::GetViewport(nwRectT<int> &viewport)
{
    viewport.Set(m_Viewport);
}

// 0x37cb30
void Renderer::PushViewport()
{
    m_ViewportStack.Add(m_Viewport);
}

// 0x37d7ac
void Renderer::PopViewport()
{
    nwRectT<int> viewport;
    viewport.Set(m_ViewportStack[m_ViewportStack.m_nCount - 1]);
    if (m_ViewportStack.m_nCount > 0)
        m_ViewportStack.Resize((unsigned int)(m_ViewportStack.m_nCount - 1));
    SetViewport(viewport);
}

// 0x31af28: the rectangle at the raster position (scaled outwards to whole pixels), within the current clip and the
// screen unless "keep" is set; with hardware clipping it also becomes the scissor rectangle
nwRectT<int> Renderer::SetClip(int x, int y, int width, int height, bool keep)
{
    if (width < 1)
        width = 1;
    if (height < 1)
        height = 1;
    nwRectT<int> rect;
    if (m_bRasterScaled) {
        rect.left = (int)floorf((float)(x + m_iRasterX) * m_fRasterScaleX);
        rect.right = (int)ceilf((float)(x + width + m_iRasterX) * m_fRasterScaleX);
        rect.top = (int)floorf((float)(y + m_iRasterY) * m_fRasterScaleY);
        rect.bottom = (int)ceilf((float)(y + height + m_iRasterY) * m_fRasterScaleY);
    } else {
        rect.left = x + m_iRasterX;
        rect.top = y + m_iRasterY;
        rect.right = rect.left + width;
        rect.bottom = rect.top + height;
    }
    if (!keep) {
        nwRectT<int> copy;
        copy.Set(rect);
        rect.Intersect(copy, m_Clip);
        nwRectT<int> *present = m_pCurrentContext->GetPresentRect();
        copy.Set(rect);
        rect.Intersect(copy, *present);
    }
    if (m_bHardwareRasterClipping)
        FlushRasterPrimitives();
    m_Clip.Set(rect);
    if (m_bHardwareRasterClipping) {
        Configuration::DeviceProfile::TransformCoordinates(rect);
        EnableScissorTest(true);
        SetScissorRect(rect);
    }
    nwRectT<int> result;
    result.Set(m_Clip);
    return result;
}

// 0x31b3dc: the whole present rectangle at raster position 0
void Renderer::SetDefaultClip()
{
    int x, y;
    GetRasterPos(x, y);
    m_Clip.Set(*m_pCurrentContext->GetPresentRect());
    SetClip(0, 0, m_Clip.right - m_Clip.left, m_Clip.bottom - m_Clip.top, false);
    SetRasterPos(x, y);
}

// 0x3190c4
void Renderer::SetNoClip()
{
    m_Clip.Set(*m_pCurrentContext->GetPresentRect());
    EnableScissorTest(false);
}

// 0x37cb20
void Renderer::PushClipState()
{
    m_ClipStack.Add(m_Clip);
}

// 0x37d22c: set again unscaled at raster position 0, without intersecting
void Renderer::PopClipState()
{
    nwRectT<int> clip;
    clip.Set(m_ClipStack[m_ClipStack.m_nCount - 1]);
    if (m_ClipStack.m_nCount > 0)
        m_ClipStack.Resize((unsigned int)(m_ClipStack.m_nCount - 1));
    PushRasterPos();
    PushRasterScale();
    SetRasterPos(0, 0);
    SetRasterScale(1.0f, 1.0f);
    SetClip(clip.left, clip.top, clip.right - clip.left, clip.bottom - clip.top, true);
    PopRasterPos();
    PopRasterScale();
}

// 0x30c948
void Renderer::SetScissorRect(nwRectT<int> &rect)
{
    SetScissorRect(rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top);
}

// 0x30c984
void Renderer::SetScissorRectFromClip()
{
    SetScissorRect(m_Clip);
}

// 0x3167c4: overlapping the present rectangle, edges included
bool Renderer::IsOnScreen(int x, int y, int width, int height)
{
    nwRectT<int> rect(x, y, width, height);
    nwRectT<int> *present = m_pCurrentContext->GetPresentRect();
    bool on = false;
    if (rect.left <= present->right && rect.top <= present->bottom && present->left <= rect.right)
        on = present->top <= rect.bottom;
    return on;
}

// 0x30cc14
void Renderer::EnableDrawTexClip(bool enable)
{
    m_bDrawTexClip = enable;
}

// 0x30cd40
void Renderer::UseHardwareRasterClipping(bool use)
{
    m_bHardwareRasterClipping = use;
}

// 0x30cdcc
void Renderer::AttachShaderTub(Reflection::nwObject *tub)
{
    m_pShaderTub = tub;
}

// 0x30cdd4
Reflection::nwObject *Renderer::GetAttachedShaderTub()
{
    return m_pShaderTub;
}

// 0x30cddc
Vector2 Renderer::GetDepthRange()
{
    return Vector2(m_fDepthNear, m_fDepthFar);
}

// 0x30d3c0
void Renderer::SetAutoMipMaps(bool enable)
{
    m_bAuto_MipMaps = enable;
}

// 0x30c3dc
void Renderer::SetRasterPos(int x, int y)
{
    m_iRasterX = x;
    m_iRasterY = y;
}

// 0x30c3e8
void Renderer::OffsetRasterPos(int dx, int dy)
{
    m_iRasterX = m_iRasterX + dx;
    m_iRasterY = m_iRasterY + dy;
}

// 0x30c404
void Renderer::GetRasterPos(int &x, int &y)
{
    x = m_iRasterX;
    y = m_iRasterY;
}

// 0x33fa68
void Renderer::PushRasterPos()
{
    m_RasterPosStack.Add(m_iRasterX);
    m_RasterPosStack.Add(m_iRasterY);
}

// 0x33ea14
void Renderer::PopRasterPos()
{
    m_iRasterY = m_RasterPosStack[m_RasterPosStack.m_nCount - 1];
    m_RasterPosStack.Pop();
    m_iRasterX = m_RasterPosStack[m_RasterPosStack.m_nCount - 1];
    m_RasterPosStack.Pop();
}

// 0x30c98c
void Renderer::SetRasterScale(float sx, float sy)
{
    m_fRasterScaleX = sx;
    m_fRasterScaleY = sy;
    m_bRasterScaled = sx != 1.0f || sy != 1.0f;
}

// 0x30c9b4
void Renderer::GetRasterScale(float &sx, float &sy)
{
    sx = m_fRasterScaleX;
    sy = m_fRasterScaleY;
}

// 0x33ca30
void Renderer::PushRasterScale()
{
    m_RasterScaleStack.Add(m_fRasterScaleX);
    m_RasterScaleStack.Add(m_fRasterScaleY);
}

// 0x33cc38
void Renderer::PopRasterScale()
{
    m_fRasterScaleY = m_RasterScaleStack[m_RasterScaleStack.m_nCount - 1];
    m_RasterScaleStack.Pop();
    m_fRasterScaleX = m_RasterScaleStack[m_RasterScaleStack.m_nCount - 1];
    m_RasterScaleStack.Pop();
    bool scaled = true;
    if (m_fRasterScaleY == 1.0f)
        scaled = m_fRasterScaleX != 1.0f;
    m_bRasterScaled = scaled;
}

// 0x30cd48
void Renderer::SetRasterTexScale(float su, float sv)
{
    m_fRasterTexScaleU = su;
    m_fRasterTexScaleV = sv;
}

// 0x30cd54
void Renderer::MultRasterTexScale(float su, float sv)
{
    m_fRasterTexScaleU = m_fRasterTexScaleU * su;
    m_fRasterTexScaleV = m_fRasterTexScaleV * sv;
}

// 0x30cd70
void Renderer::GetRasterTexScale(float &su, float &sv)
{
    su = m_fRasterTexScaleU;
    sv = m_fRasterTexScaleV;
}

// 0x33ca78
void Renderer::PushRasterTexScale()
{
    m_RasterTexScaleStack.Add(m_fRasterTexScaleU);
    m_RasterTexScaleStack.Add(m_fRasterTexScaleV);
}

// 0x33ccd4
void Renderer::PopRasterTexScale()
{
    m_fRasterTexScaleV = m_RasterTexScaleStack[m_RasterTexScaleStack.m_nCount - 1];
    m_RasterTexScaleStack.Pop();
    m_fRasterTexScaleU = m_RasterTexScaleStack[m_RasterTexScaleStack.m_nCount - 1];
    m_RasterTexScaleStack.Pop();
}

// 0x30cc1c
void Renderer::SetRasterAngle(const float &angle)
{
    m_fRasterAngle = angle;
}

// 0x30cc28
float Renderer::GetRasterAngle()
{
    return m_fRasterAngle;
}

// 0x33ca68
void Renderer::PushRasterAngle()
{
    m_RasterAngleStack.Add(m_fRasterAngle);
}

// 0x33ccb8
void Renderer::PopRasterAngle()
{
    m_fRasterAngle = m_RasterAngleStack[m_RasterAngleStack.m_nCount - 1];
    m_RasterAngleStack.Pop();
}

// 0x30cc30: rotates a point by the raster angle (degrees); the quarter and half turns are exact
void Renderer::TransformByAngle(float *point, float *result)
{
    float angle = m_fRasterAngle;
    if (angle == 0.0f) {
        result[0] = point[0];
        result[1] = point[1];
        return;
    }
    if (angle == -90.0f) {
        result[0] = point[1];
        result[1] = -point[0];
        return;
    }
    if (angle == 90.0f) {
        result[0] = -point[1];
        result[1] = point[0];
        return;
    }
    float x = point[0];
    if (angle == 180.0f) {
        result[0] = -x;
        result[1] = -point[1];
        return;
    }
    float radians = angle * 3.14159274f / 180.0f;
    float c = cosf(radians);
    float s = sinf(radians);
    result[0] = std::fma(x, c, -(s * point[1]));
    result[1] = std::fma(point[1], c, s * point[0]);
}

// 0x30c46c: a change of type draws what is batched first
void Renderer::SetRasterPrimitivesType(PrimitiveType_t type)
{
    if (type != m_iRasterPrimitiveType)
        FlushRasterPrimitives();
    m_iRasterPrimitiveType = type;
}

// 0x30c4a8
PrimitiveType_t Renderer::GetRasterPrimitivesType()
{
    return (PrimitiveType_t)m_iRasterPrimitiveType;
}

// 0x30c9c8
void Renderer::SetRasterFillMode(RasterFillMode_t mode)
{
    m_iRasterFillMode = mode;
}

// 0x30c9e8
void Renderer::SetRasterGradientColors(const Color &topLeft, const Color &topRight, const Color &bottomRight, const Color &bottomLeft)
{
    m_GradientColors[0] = topLeft;
    m_GradientColors[1] = topRight;
    m_GradientColors[2] = bottomRight;
    m_GradientColors[3] = bottomLeft;
}

// 0x31a368: at the raster position
void Renderer::SetRasterGradientRect(int x, int y, int width, int height)
{
    m_GradientRect.left = x;
    m_GradientRect.top = y;
    m_GradientRect.right = x + width;
    m_GradientRect.bottom = y + height;
    m_GradientRect.Offset(m_iRasterX, m_iRasterY);
}

// 0x31a460
void Renderer::SetRasterGradientRect(const nwRectT<int> &rect)
{
    m_GradientRect.Set(rect);
    m_GradientRect.Offset(m_iRasterX, m_iRasterY);
}

// 0x30cd84: draws what is batched, then the blend for the source only
void Renderer::SetRasterBlendFunc(BlendFunc_t func)
{
    Fence();
    SetBlendFunc(func, (BlendFunc_t)0);
}

// 0x30cdbc
void Renderer::SetRasterBlendFuncDefault()
{
    SetRasterBlendFunc(BLEND_DEFAULT);
}

// 0x30cdc4
void Renderer::SetRasterBlendFuncNone()
{
    SetRasterBlendFunc(BLEND_NONE);
}

// 0x30ca40: each vertex colour times the gradient at its place in the gradient rectangle; down the left and right
// edges first (rounded to whole values), then across
void Renderer::ApplyFillGradient(VertexFormat::VT_V2FC4BT2F *vertices, int count)
{
    for (int i = 0; i < count; i++) {
        VertexFormat::VT_V2FC4BT2F &vertex = vertices[i];
        float across = (vertex.x - (float)m_GradientRect.left) / (float)(m_GradientRect.right - m_GradientRect.left);
        float down = (vertex.y - (float)m_GradientRect.top) / (float)(m_GradientRect.bottom - m_GradientRect.top);
        const unsigned char *topLeft = (const unsigned char *)&m_GradientColors[0];
        const unsigned char *topRight = (const unsigned char *)&m_GradientColors[1];
        const unsigned char *bottomRight = (const unsigned char *)&m_GradientColors[2];
        const unsigned char *bottomLeft = (const unsigned char *)&m_GradientColors[3];
        for (int c = 0; c < 4; c++) {
            int left = ToInt(std::fma((float)((int)bottomLeft[c] - (int)topLeft[c]), down, (float)topLeft[c]));
            int right = ToInt(std::fma((float)((int)bottomRight[c] - (int)topRight[c]), down, (float)topRight[c]));
            int value = ToInt(std::fma((float)(right - left), across, (float)left));
            vertex.color[c] = (unsigned char)((value * (int)vertex.color[c]) / 255);
        }
    }
}

// 0x4068e4: adds vertices (transformed, scaled, rotated and moved to the raster position, colours times the modulate
// colour) and their indices to the batch; over 8192 batched vertices draws the batch first
void Renderer::UploadRasterPoints(VertexFormat::VT_V2FC4BT2F *vertices, const int &count, unsigned short *indices, const int &indexCount)
{
    if (vertices == nullptr || count == 0)
        return;
    if (m_RasterVertices.m_nCount > 0x2000)
        FlushRasterPrimitives();
    int first = m_RasterVertices.m_nCount;
    m_RasterVertices.Resize((unsigned int)(first + count));
    VertexFormat::VT_V2FC4BT2F *out = &m_RasterVertices[0] + first;
    float rotated[2] = {0.0f, 0.0f};
    bool white = m_ColorModulate.IsWhite();
    bool identity = m_Transform.IsIdentity();
    VertexFormat::VT_V2FC4BT2F *target = out;
    for (int i = 0; i < count; i++) {
        const VertexFormat::VT_V2FC4BT2F &in = vertices[i];
        if (!identity) {
            Vector3 point(in.x, in.y, 0.0f);
            point = m_Transform.TransformPoint(point);
            target->x = point.x;
            target->y = point.y;
        } else {
            target->x = in.x;
            target->y = in.y;
        }
        target->x = target->x * m_fRasterScaleX;
        target->y = target->y * m_fRasterScaleY;
        if (m_fRasterAngle != 0.0f) {
            TransformByAngle(&target->x, rotated);
            target->x = rotated[0];
            target->y = rotated[1];
        }
        target->x = target->x + (float)m_iRasterX;
        target->y = target->y + (float)m_iRasterY;
        target->u = in.u;
        target->v = in.v;
        if (white) {
            for (int c = 0; c < 4; c++)
                target->color[c] = in.color[c];
        } else {
            const unsigned char *modulate = (const unsigned char *)&m_ColorModulate;
            for (int c = 0; c < 4; c++)
                target->color[c] = (unsigned char)(((int)in.color[c] * (int)modulate[c]) / 255);
        }
        target++;
    }
    if (indices != nullptr) {
        m_RasterIndices.Resize((unsigned int)(m_RasterIndices.m_nCount + indexCount));
        int total = m_RasterIndices.m_nCount;
        unsigned short *data = total != 0 ? &m_RasterIndices[0] : nullptr;
        for (int i = 0; i < indexCount; i++)
            data[total - indexCount + i] = (unsigned short)(first + indices[i]);
    }
    if (m_iRasterFillMode == RASTER_FILL_GRADIENT)
        ApplyFillGradient(out, count);
}

// 0x406bd0: a textured quad as two triangles; texture coordinates in texels of the texture bound to unit 0. Bit 0 of
// "flip" mirrors it across, bit 1 up and down; "offset" moves the top edge sideways (for italics).
void Renderer::DrawTexi(int x, int y, int width, int height, int u, int v, int texWidth, int texHeight, int flip, int offset)
{
    SetRasterPrimitivesType(PRIMITIVE_TRIANGLES);
    if (width <= 0 || height <= 0)
        return;
    VertexFormat::VT_V2FC4BT2F quad[4];
    quad[0].x = (float)(x + offset);
    quad[0].y = (float)y;
    quad[1].x = (float)(x + width + offset);
    quad[1].y = (float)y;
    quad[2].x = (float)x;
    quad[2].y = (float)(y + height);
    quad[3].x = (float)(x + width);
    quad[3].y = (float)(y + height);
    if ((flip & 1) != 0) {
        float w = (float)width;
        quad[0].x = quad[0].x + w;
        quad[1].x = quad[1].x - w;
        quad[2].x = quad[2].x + w;
        quad[3].x = quad[3].x - w;
    }
    if ((flip & 2) != 0) {
        float h = (float)height;
        quad[0].y = quad[0].y + h;
        quad[1].y = quad[0].y;
        quad[2].y = quad[2].y - h;
        quad[3].y = quad[2].y;
    }
    quad[0].u = (float)u;
    quad[2].u = (float)u;
    quad[0].v = (float)v;
    quad[1].u = (float)(u + texWidth);
    quad[1].v = (float)v;
    quad[2].v = (float)(v + texHeight);
    quad[3].u = (float)(u + texWidth);
    quad[3].v = (float)(v + texHeight);
    int textureWidth, textureHeight;
    if (m_pTextures[0] == nullptr) {
        textureWidth = 1;
        textureHeight = 1;
    } else {
        textureWidth = m_pTextures[0]->m_nTextureWidth;
        textureHeight = m_pTextures[0]->m_nTextureHeight;
    }
    float scaleU = m_fRasterTexScaleU / (float)textureWidth;
    float scaleV = m_fRasterTexScaleV / (float)textureHeight;
    for (int i = 0; i < 4; i++) {
        memcpy(quad[i].color, &m_Color, 4);
        quad[i].u = quad[i].u * scaleU;
        quad[i].v = std::fma(-quad[i].v, scaleV, 1.0f);
    }
    unsigned short indices[6] = {0, 2, 1, 2, 3, 1};
    int counts[2] = {4, 6};
    UploadRasterPoints(quad, counts[0], indices, counts[1]);
}

// 0x40db50: a quad of the current colour with no texture bound
void Renderer::FillRect(int x, int y, int width, int height)
{
    int unit = 0;
    SetTexture(unit, nullptr);
    DrawTexi(x, y, width, height, 0, 0, 4, 4, 0, 0);
}

// 0x413de8
void Renderer::FillRect(nwRectT<int> rect)
{
    FillRect(rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top);
}

// 0x413e08: a one-pixel outline
void Renderer::DrawRect(int x, int y, int width, int height)
{
    FillRect(x, y, width, 1);
    FillRect(x, y + height - 1, width, 1);
    FillRect(x, y + 1, 1, height - 2);
    FillRect(x + width - 1, y + 1, 1, height - 2);
}

} } }
