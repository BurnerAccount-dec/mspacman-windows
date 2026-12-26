// NamcoWorks::Grin::Layers::MomongaLayer, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/Layers/MomongaLayer.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorks/System/Resources/ResourceItem.h"
#include "NamcoWorks/System/Resources/ResourceManager.h"
#include "NamcoWorksApi/Time/HighResTimer.h"

namespace NamcoWorks { namespace Grin { namespace Layers {

using NamcoWorksApi::Time::HighResTimer;
using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::nwRectT;
using System::Importers::ImageData;
using System::Importers::Momonga::MomongaSprite;
using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;
using System::Reflection::nw_property;
using System::Rendering::Renderer;
using System::Resources::ResourceItem;
using System::Resources::ResourceManager;

ClassDesc *MomongaLayer::CD;

// 0x398b4c
MomongaLayer::MomongaLayer()
{
    m_ModulesBound.bottom = 0;
    m_ModulesBound.right = 0;
    m_ModulesBound.top = 0;
    m_ModulesBound.left = 0;
    m_pMomonga = nullptr;
    m_iAnim = -1;
    m_iFrame = -1;
    m_iModule = -1;
    m_fScaleX = 1.0f;
    m_fScaleY = 1.0f;
    m_iPaintFlags = 0;
    m_sMomongaName = (char *)"";
    m_nMomongaId = -1;
    m_sImageName = (char *)"";
    m_sPaintAnim = "";
    m_sPaintFrame = "";
    m_sPaintModule = "";
    m_bLooping.SetYesNo();
    m_bLooping = 1;
    m_fAnimFramerate = 25.0f;
    m_bSharedMomonga = false;
    m_nAnimTimer = HighResTimer::GetClockValue(false);
    m_color = Color(Color::WHITE);
    MomongaLayer::DoAddProperties();
}

// 0x3990c4
void *MomongaLayer::InstantiateClass()
{
    return new MomongaLayer();
}

// 0x2b3434
ClassDesc *MomongaLayer::GetCD()
{
    return CD;
}

// 0x363070
bool MomongaLayer::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x358b08
bool MomongaLayer::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x380978
MomongaLayer::~MomongaLayer()
{
    DeleteMomonga();
}

// 0x32ecd8: the sprite's name, else its ID, else the image's name
String MomongaLayer::GetDescription()
{
    if (m_sMomongaName.m_sValue.Length() < 1) {
        if (-1 < (int)m_nMomongaId) {
            return m_nMomongaId.ToString();
        }
        if (m_sImageName.m_sValue.Length() < 1) {
            return String("none");
        }
        return String(m_sImageName.m_sValue);
    }
    return String(m_sMomongaName.m_sValue);
}

// 0x390f68
void MomongaLayer::OnPropertyChanged(nw_property *property)
{
    Layer::OnPropertyChanged(property);
    ResourceManager *resources = ResourceManager::m_pKernelModuleInst;
    if (property == &m_sMomongaName) {
        if (ResourceManager::m_pKernelModuleInst != nullptr) {
            System::IO::FileType_t type = (System::IO::FileType_t)3;
            System::IO::FileDescriptor file(m_sMomongaName.m_sValue, type);
            ResourceItem *item = resources->GetResource(file);
            if (item != nullptr) {
                m_sImageName.m_sValue = "";
                m_nMomongaId = -1;
                DeleteMomonga();
                m_pMomonga = (MomongaSprite *)item->m_pData;
                m_bSharedMomonga = true;
                m_sPaintModule.m_sValue = "";
                m_sPaintAnim.m_sValue = "";
                m_sPaintFrame.m_sValue = "";
                m_iAnim = -1;
                m_iModule = -1;
                m_iFrame = -1;
            }
        }
        UpdateSize();
        ResetAnimTimer();
    }
    if (property == &m_sImageName) {
        System::IO::FileType_t type = (System::IO::FileType_t)1;
        System::IO::FileDescriptor file(m_sImageName.m_sValue, type);
        ImageData *image = nullptr;
        ResourceItem *item;
        if (ResourceManager::m_pKernelModuleInst != nullptr &&
            (item = ResourceManager::m_pKernelModuleInst->GetResource(file)) != nullptr) {
            image = (ImageData *)item->m_pData;
            if (image != nullptr) {
                DeleteMomonga();
                m_pMomonga = new MomongaSprite();
                m_pMomonga->SetImage(image);
                m_pMomonga->MakeDefaultModuleFrameAnim(file);
                m_bSharedMomonga = false;
            }
        }
        if (image != nullptr && m_pMomonga != nullptr) {
            m_iAnim = -1;
            m_iFrame = -1;
            m_iModule = 0;
            m_sPaintAnim.m_sValue = "";
            m_sPaintFrame.m_sValue = "";
            m_sPaintModule.m_sValue = m_pMomonga->m_ppModuleNames[0];
            m_sMomongaName.m_sValue = "";
            m_nMomongaId = -1;
        }
        m_bLooping.m_iValue = 0;
        UpdateSize();
    }
    if (property == &m_sPaintAnim) {
        if (m_sPaintAnim.m_sValue.Length() == 0) {
            m_iAnim = -1;
        } else if (m_pMomonga != nullptr) {
            m_iAnim = m_pMomonga->GetAnimationByName(m_sPaintAnim.m_sValue.c_str());
            if (m_iAnim < 0) {
                m_sPaintAnim.m_sValue = "";
            } else {
                m_sPaintFrame.m_sValue = "";
                m_sPaintModule.m_sValue = "";
                m_iFrame = 0;
                m_iModule = 0;
            }
        }
        UpdateSize();
        ResetAnimTimer();
    }
    if (property == &m_sPaintFrame) {
        if (m_sPaintFrame.m_sValue.Length() == 0) {
            m_iFrame = -1;
        } else if (m_pMomonga != nullptr) {
            m_iFrame = m_pMomonga->GetFrameByName(m_sPaintFrame.c_str());
            if (m_iFrame < 0) {
                m_sPaintFrame.m_sValue = "";
            } else {
                m_sPaintModule.m_sValue = "";
                m_sPaintAnim.m_sValue = "";
                m_iAnim = -1;
                m_iModule = -1;
            }
        }
        UpdateSize();
    }
    if (property == &m_sPaintModule) {
        if (m_sPaintModule.m_sValue.Length() == 0) {
            m_iModule = -1;
        } else if (m_pMomonga != nullptr) {
            m_iModule = m_pMomonga->GetModuleByName(m_sPaintModule.c_str());
            if (m_iModule < 0) {
                m_iModule = m_pMomonga->GetModuleByNameSubString(m_sPaintModule.c_str());
            }
            if (m_iModule < 0) {
                m_sPaintModule.m_sValue = "";
            } else {
                m_sPaintFrame.m_sValue = "";
                m_sPaintAnim.m_sValue = "";
                m_iFrame = -1;
                m_iAnim = -1;
            }
        }
        UpdateSize();
    }
    bool enable = false;
    if (m_pMomonga != nullptr) {
        enable = m_sImageName.m_sValue.Length() == 0;
    }
    EnableMomongaFields(enable);
}

// 0x398a34
void MomongaLayer::DoAddProperties()
{
    Layer::DoAddProperties();
    AddCategory("Source");
    AddProperty("Momonga", "m_sMomongaName", &m_sMomongaName);
    AddProperty("MomongaId", "m_nMomongaId", &m_nMomongaId);
    AddProperty("Image", "m_sImageName", &m_sImageName);
    AddCategory("Specific");
    AddProperty("Animation", "m_sPaintAnim", &m_sPaintAnim);
    AddProperty("Frame", "m_sPaintFrame", &m_sPaintFrame);
    AddProperty("Module (prefix)", "m_sPaintModule", &m_sPaintModule);
    AddProperty("Loop", "m_bLooping", &m_bLooping);
    AddProperty("Framerate", "m_fAnimFramerate", &m_fAnimFramerate);
}

// 0x39083c: the largest frame of the animation, else the frame's or the module's size (0 by 0 with none)
void MomongaLayer::UpdateSize()
{
    int width;
    int height;
    int anim = m_iAnim;
    if (anim < 0) {
        int frame = m_iFrame;
        if (frame < 0) {
            int module = m_iModule;
            if (module < 0) {
                height = 0;
                width = 0;
            } else {
                width = m_pMomonga->m_pModuleWidth[module];
                height = m_pMomonga->m_pModuleHeight[module];
            }
        } else {
            width = m_pMomonga->m_pFrameWidth[frame];
            height = m_pMomonga->m_pFrameHeight[frame];
        }
    } else {
        MomongaSprite *momonga = m_pMomonga;
        height = -100000;
        width = -100000;
        for (int i = 0; i < (int)momonga->m_pAnimLength[anim]; i++) {
            int frame = momonga->m_ppAnimFrames[anim][i];
            short frameWidth = momonga->m_pFrameWidth[frame];
            short frameHeight = momonga->m_pFrameHeight[frame];
            if (width < frameWidth) {
                width = frameWidth;
            }
            if (height < frameHeight) {
                height = frameHeight;
            }
        }
    }
    SetSize(width, height);
}

// 0x2b6adc
void MomongaLayer::UpdateSpecific(long long)
{
}

// 0x40daa4: a size below 1 takes the layer's; nothing is drawn with a size of 0
void MomongaLayer::PaintSpecific(Renderer *renderer, const int &x, const int &y, const int &width, const int &height)
{
    if (m_pMomonga == nullptr) {
        return;
    }
    UpdateAnimFrame();
    int w = width;
    if (w < 1) {
        w = GetWidth();
    }
    int h = height;
    if (h < 1) {
        h = GetHeight();
    }
    if (h != 0 && w != 0) {
        __Paint(renderer, x, y);
    }
}

// 0x398f30
MomongaLayer *MomongaLayer::CreateLayerFromImage(const char *name)
{
    MomongaLayer *layer = new MomongaLayer();
    String text(name);
    layer->m_sImageName = text;
    return layer;
}

// 0x398fdc
MomongaLayer *MomongaLayer::CreateLayerFromModule(const char *momonga, const char *module)
{
    MomongaLayer *layer = new MomongaLayer();
    String text(momonga);
    layer->m_sMomongaName = text;
    String text2(module);
    layer->m_sPaintModule = text2;
    return layer;
}

// 0x2de0a0
void MomongaLayer::ResetAnimTimer()
{
    m_nAnimTimer = HighResTimer::GetClockValue(false);
}

// 0x2de0c4
bool MomongaLayer::IsValid()
{
    return m_pMomonga != nullptr;
}

// 0x2de0d4
void MomongaLayer::SetScale(float scaleX, float scaleY)
{
    m_fScaleX = scaleX;
    m_fScaleY = scaleY;
}

// 0x2de0e0
MomongaSprite *MomongaLayer::GetMomonga()
{
    return m_pMomonga;
}

// 0x2de0e8
ImageData *MomongaLayer::GetImage()
{
    ImageData *image = nullptr;
    if (m_pMomonga != nullptr) {
        image = m_pMomonga->m_pImage;
    }
    return image;
}

// 0x2efc74
void MomongaLayer::EnableMomongaFields(bool enable)
{
    m_sPaintAnim.SetEnabled(enable);
    m_sPaintFrame.SetEnabled(enable);
    m_sPaintModule.SetEnabled(enable);
    m_bLooping.SetEnabled(enable);
    m_fAnimFramerate.SetEnabled(enable);
}

// 0x2f588c: the next frame once a frame's time has passed; at the end a looping animation starts again, and one that
// does not loop is left one frame past its last (which is then read when it is painted)
void MomongaLayer::UpdateAnimFrame()
{
    if (m_pMomonga != nullptr && -1 < m_iAnim) {
        long long now = HighResTimer::GetClockValue(false);
        long long last = m_nAnimTimer;
        float framerate = (float)m_fAnimFramerate;
        if (1000.0f / framerate < (float)(now - last)) {
            int frame = m_iFrame;
            m_iFrame = frame + 1;
            if ((int)m_pMomonga->m_pAnimLength[m_iAnim] <= frame + 1) {
                if (m_bLooping.m_iValue == 0) {
                    m_iFrame = m_pMomonga->m_pAnimLength[m_iAnim];
                } else {
                    m_iFrame = 0;
                }
            }
            m_nAnimTimer = now;
        }
    }
}

// 0x327fe8: how many modules' names start with the prefix (-1 with no sprite); their bounds go to m_ModulesBound
int MomongaLayer::HasModuleWithPrefix(const char *prefix)
{
    int count;
    if (m_pMomonga == nullptr) {
        count = -1;
    } else {
        m_ModulesBound.left = 0;
        m_ModulesBound.top = 0;
        count = 0;
        m_ModulesBound.right = 0;
        m_ModulesBound.bottom = 0;
        for (int i = 0; i < (int)m_pMomonga->m_nModules; i++) {
            String name(m_pMomonga->m_ppModuleNames[i]);
            if (name.Find(prefix) == 0) {
                MomongaSprite *momonga = m_pMomonga;
                int x = momonga->m_pModuleX[i];
                int y = momonga->m_pModuleY[i];
                int width = momonga->m_pModuleWidth[i];
                int height = momonga->m_pModuleHeight[i];
                nwRectT<int> rect(x, y, width, height);
                if (m_ModulesBound.right - m_ModulesBound.left < 1) {
                    m_ModulesBound.Set(rect);
                } else {
                    nwRectT<int> bound;
                    bound.Set(m_ModulesBound);
                    m_ModulesBound.Combine(bound, rect);
                }
                count = count + 1;
            }
        }
    }
    return count;
}

// 0x32b3ac: the layer's own sprite is deleted; the names are cleared either way
void MomongaLayer::DeleteMomonga()
{
    if (!m_bSharedMomonga && m_pMomonga != nullptr) {
        delete m_pMomonga;
        m_pMomonga = nullptr;
    }
    m_sPaintAnim.m_sValue = "";
    m_sPaintFrame.m_sValue = "";
    m_sPaintModule.m_sValue = "";
}

// 0x32b414: what to draw, by index (-1 leaves it)
void MomongaLayer::SetParameters(MomongaSprite *momonga, const int &anim, const int &frame, const int &module)
{
    m_pMomonga = momonga;
    if (-1 < anim) {
        m_iAnim = anim;
        m_iFrame = 0;
        m_iModule = 0;
        m_sPaintAnim.m_sValue = momonga->m_ppAnimNames[anim];
    }
    if (-1 < frame) {
        m_iFrame = frame;
        m_iModule = 0;
        m_sPaintFrame.m_sValue = m_pMomonga->m_ppFrameNames[frame];
    }
    if (-1 < module) {
        m_iModule = module;
        m_sPaintModule.m_sValue = m_pMomonga->m_ppModuleNames[module];
    }
}

// 0x40d70c: stretched to the size, or repeated from the position and clipped to the size
void MomongaLayer::PaintModuleScaled(Renderer *renderer, int module, const int &x, const int &y, const int &width,
                                     const int &height, bool repeated)
{
    if (module < 0 || m_pMomonga == nullptr) {
        return;
    }
    int moduleWidth = m_pMomonga->GetModuleWidth(module);
    int moduleHeight = m_pMomonga->GetModuleHeight(module);
    if (moduleHeight == 0 || moduleWidth == 0) {
        return;
    }
    int w = width;
    int h = height;
    if (!repeated) {
        renderer->PushRasterPos();
        renderer->PushRasterScale();
        renderer->OffsetRasterPos(x, y);
        renderer->SetRasterScale((float)w / (float)moduleWidth, (float)h / (float)moduleHeight);
        m_pMomonga->PaintModule(module, 0, 0, 0);
        renderer->PopRasterScale();
        renderer->PopRasterPos();
        return;
    }
    int columns = w / moduleWidth;
    int rows = h / moduleHeight;
    if (w != columns * moduleWidth) {
        columns = columns + 1;
    }
    if (h != rows * moduleHeight) {
        rows = rows + 1;
    }
    renderer->PushClipState();
    renderer->SetClip(x, y, width, height, false);
    int offsetY = 0;
    for (int i = 0; i < rows; i++) {
        int offsetX = 0;
        for (int j = 0; j < columns; j++) {
            m_pMomonga->PaintModule(module, offsetX + x, offsetY + y, 0);
            offsetX = offsetX + moduleWidth;
        }
        offsetY = offsetY + moduleHeight;
    }
    renderer->PopClipState();
}

// 0x40d940: the animation's frame (or the frame) at its offset, scaled by the layer's scale; a module is stretched to
// the layer (and the scale is set after it is drawn)
void MomongaLayer::__Paint(Renderer *renderer, const int &x, const int &y)
{
    int anim = m_iAnim;
    int frame = m_iFrame;
    int offsetX;
    int offsetY;
    int paintFrame;
    if (anim < 0 || frame < 0) {
        if (frame < 0) {
            if (m_iModule < 0) {
                return;
            }
            int width = m_Layout.right - m_Layout.left;
            int height = m_Layout.bottom - m_Layout.top;
            PaintModuleScaled(renderer, m_iModule, x, y, width, height, false);
            m_pMomonga->SetScale(m_fScaleX, m_fScaleY);
            m_pMomonga->SetScale(1.0f, 1.0f);
            return;
        }
        MomongaSprite *momonga = m_pMomonga;
        offsetX = momonga->m_pFramePosX[frame];
        offsetY = momonga->m_pFramePosY[frame];
        momonga->SetScale(m_fScaleX, m_fScaleY);
        paintFrame = m_iFrame;
    } else {
        MomongaSprite *momonga = m_pMomonga;
        offsetX = momonga->m_ppAnimFrameX[anim][frame];
        paintFrame = momonga->m_ppAnimFrames[anim][frame];
        offsetY = momonga->m_ppAnimFrameY[anim][frame];
        momonga->SetScale(m_fScaleX, m_fScaleY);
    }
    int flags = (int)m_iPaintFlags;
    m_pMomonga->PaintFrame(paintFrame, offsetX + x, offsetY + y, flags);
    m_pMomonga->SetScale(1.0f, 1.0f);
}

} } }
