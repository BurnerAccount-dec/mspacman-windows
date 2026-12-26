// InitialLoadingPage, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/InitialLoadingPage.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "Game/TitlePage.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorks/System/Resources/ResourceItem.h"
#include "NamcoWorksApi/Time/HighResTimer.h"
#include "Platform/Log.h"

using NamcoWorks::Grin::Appearance;
using NamcoWorks::System::Importers::Momonga::MomongaSprite;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;
using NamcoWorks::System::Rendering::Renderer;
using NamcoWorksApi::Time::HighResTimer;
using NamcoWorksApi::Types::Color;

bool InitialLoadingPage::m_bIgnoreFirstFrame;
ClassDesc *InitialLoadingPage::CD;

// 0x3d607c
InitialLoadingPage::InitialLoadingPage()
    : m_nTime(0), m_nLoaded(0), m_nLoadedAtStart(0), m_nTotal(0), m_eState(STATE_LOADING),
      m_nStartTime(HighResTimer::GetClockValue(false))
{
    SetSuportsAnimations(false);
    m_bIgnoreFirstFrame = true;
}

// 0x3d6158
InitialLoadingPage::~InitialLoadingPage()
{
}

// 0x3d6114
void *InitialLoadingPage::InstantiateClass()
{
    return new InitialLoadingPage();
}

// 0x2b3a80
ClassDesc *InitialLoadingPage::GetCD()
{
    return CD;
}

// 0x36447c
bool InitialLoadingPage::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x354c0c
bool InitialLoadingPage::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x35b67c
void InitialLoadingPage::OnPageLoaded()
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    m_nTime = 0;
    m_bIgnoreFirstFrame = true;
    m_nLoaded = window->GetLoadedResourcesCounter();
    m_nLoadedAtStart = m_nLoaded;
    m_nTotal = window->GetResourcesTotalCounter();
    if (m_nTotal <= m_nLoaded)
        m_eState = STATE_DONE;
    CustomMenuPage::OnPageLoaded();
}

// 0x2ee70c
void InitialLoadingPage::OnPageUnloaded()
{
    CustomMenuPage::OnPageUnloaded();
    _nwKrnOutPrintfI(">>>>>>>>>>>>>>>>>>>>InitialLoadingPage: duration=%d\n", (int)(HighResTimer::GetClockValue(false) - m_nStartTime));
}

// 0x4234ac: on to the next page once everything is loaded. The animation runs at most a tenth of a second a frame.
int InitialLoadingPage::OnUpdate(long long ticks)
{
    CustomMenuPage::OnUpdate(ticks);
    if (m_eState == STATE_DONE) {
        DoAction(ACTION_CONTINUE);
        return 0;
    }
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    m_nTotal = window->GetResourcesTotalCounter();
    m_nLoaded = window->GetLoadedResourcesCounter();
    if (m_nTotal <= m_nLoaded)
        m_eState = STATE_DONE;
    m_nTime = m_nTime + (100 < ticks ? 100 : ticks);
    return 0;
}

// 0x3d876c
void InitialLoadingPage::DoAction(unsigned int action)
{
    if (action == ACTION_CONTINUE)
        PacManTEWindow::GetInstance()->GetGameInstance()->SetPage(new TitlePage(), false);
}

// 0x40f164: only black once everything is loaded
void InitialLoadingPage::OnPaint(Renderer *renderer, Appearance *appearance)
{
    PaintLoading((unsigned long long)m_nTime, m_Layout.right - m_Layout.left, m_Layout.bottom - m_Layout.top, renderer,
                 appearance, STATE_RELOAD <= m_eState);
}

// 0x40f044: black, with the animation on it
void InitialLoadingPage::PaintLoading(unsigned long long time, int width, int height, Renderer *renderer,
                                      Appearance *appearance, bool blank)
{
    renderer->PushColor();
    renderer->SetRasterFillMode(NamcoWorks::System::Rendering::RASTER_FILL_GRADIENT);
    renderer->SetRasterGradientRect(0, 0, width, height);
    Color black((int)0xff000000);
    renderer->SetRasterGradientColors(black, black, black, black);
    renderer->FillRect(0, 0, width, height);
    renderer->SetRasterFillMode(NamcoWorks::System::Rendering::RASTER_FILL_PLAIN);
    renderer->PopColor();
    if (!blank)
        PaintLoadingPacManAttract(time, width, height, renderer, appearance);
}

// one of the sprite's animations at a time in 25ths of a second, repeated, its first frame's middle at the window's
static void PaintLoop(MomongaSprite *sprite, const char *name, unsigned long long tick, int width, int height)
{
    int anim = sprite->GetAnimationByName(name);
    int length = sprite->GetAnimTicks(anim);
    int frame = sprite->GetAnimFrameFromTick(anim, length != 0 ? (int)(tick % (unsigned long long)length) : (int)tick);
    int first = sprite->m_ppAnimFrames[anim][0];
    float frameWidth = (float)sprite->m_pFrameWidth[first];
    float frameHeight = (float)sprite->m_pFrameHeight[first];
    sprite->PaintAnimFrame(anim, frame, (int)(frameWidth * 0.5f + ((float)width - frameWidth) * 0.5f),
                           (int)(frameHeight * 0.5f + ((float)height - frameHeight) * 0.5f), 0);
}

// 0x40d3c4: a frame around the page, the moving "loading", and Ms. PAC-MAN; nothing in the first frame
void InitialLoadingPage::PaintLoadingPacManAttract(unsigned long long time, int width, int height, Renderer *, Appearance *)
{
    MomongaSprite *sprite = (MomongaSprite *)PacManTEWindow::GetInstance()->GetPooledResource(ResourcesPool::SPRITE_OBJECTS, -1)->m_pData;
    if (m_bIgnoreFirstFrame) {
        m_bIgnoreFirstFrame = false;
        return;
    }
    unsigned long long tick = (time * 25) / 1000;
    PaintLoop(sprite, "ATTRACT_FRAME", tick, width, height);
    PaintLoop(sprite, "loading_loop", tick, width, height);
    PaintLoop(sprite, "loading_ms.pac-man", tick, width, height);
}
