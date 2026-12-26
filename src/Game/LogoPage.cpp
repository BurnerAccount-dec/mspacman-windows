// LogoPage, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/LogoPage.h"
#include "Game/InitialLoadingPage.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorks/System/Input/TouchOutputEvent.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorks/System/Resources/ResourceItem.h"

using NamcoWorks::Grin::Appearance;
using NamcoWorks::System::Importers::Momonga::MomongaSprite;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;
using NamcoWorks::System::Rendering::Renderer;
using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;

static const float LOGO_TIME = 4000.0f;     // milliseconds

std::atomic<bool> LogoPage::s_bLogosFinished;
ClassDesc *LogoPage::CD;

// 0x3d61ec
LogoPage::LogoPage() : m_pLogo(nullptr), m_bFirstUpdate(false), m_fTime(0.0f)
{
    SetSuportsAds(false);
    SetBkgColor(Color::WHITE);
}

// 0x3d62c0
LogoPage::~LogoPage()
{
}

// 0x3d627c
void *LogoPage::InstantiateClass()
{
    return new LogoPage();
}

// 0x2b3a20
ClassDesc *LogoPage::GetCD()
{
    return CD;
}

// 0x364428
bool LogoPage::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x354bac
bool LogoPage::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x36bf28
void LogoPage::OnPageLoaded()
{
    m_pLogo = (MomongaSprite *)PacManTEWindow::GetInstance()->GetPooledResource(ResourcesPool::SPRITE_NAMCO_LOGO, -1)->m_pData;
    m_bFirstUpdate = true;
    s_bLogosFinished = false;
    CustomMenuPage::OnPageLoaded();
}

// 0x2b45f4
void LogoPage::OnPageUnloaded()
{
    m_pLogo = nullptr;
    s_bLogosFinished = true;
    CustomMenuPage::OnPageUnloaded();
}

// 0x3d53f0
int LogoPage::OnUpdate(long long ticks)
{
    CustomMenuPage::OnUpdate(ticks);
    if (PacManTEWindow::GetSplashEnded()) {
        if (m_bFirstUpdate) {
            m_bFirstUpdate = false;
        } else {
            m_fTime = m_fTime + (float)ticks;
            if (LOGO_TIME < m_fTime)
                DoAction(ACTION_CONTINUE);
        }
    }
    return 0;
}

// 0x2ebde8
bool LogoPage::OnTouch(TouchOutputEvent *event)
{
    if (event->m_eType == 1)
        ResetCounter();
    CustomMenuPage::OnTouch(event);
    return true;
}

// 0x2caaf4: the logo is over
void LogoPage::ResetCounter()
{
    if (m_fTime < LOGO_TIME)
        m_fTime = 5250.0f;
}

// 0x42c8e4
void LogoPage::DoAction(unsigned int action)
{
    if (action == ACTION_CONTINUE)
        PacManTEWindow::GetInstance()->GetGameInstance()->SetPage(new InitialLoadingPage(), false);
    else if (action == ACTION_BACK)
        PacManTEWindow::StopThreadAndDestroy();
}

// how much of the logo shows, 0 to 255: nothing for half a second at each end, all of it for a second and a half in
// the middle, and three quarters of a second to fade between them
static float LogoOpacity(float time)
{
    if (time < 500.0f || 3500.0f < time)
        return 0.0f;
    if (time < 1250.0f)
        return ((time - 500.0f) / 750.0f) * 255.0f;
    if (2750.0f < time)
        return 255.0f - ((time - 2750.0f) / 750.0f) * 255.0f;
    return 255.0f;
}

// 0x40f528: the logo in the middle, under a veil of the background's colour
void LogoPage::PaintLogo(Renderer *renderer, MomongaSprite *sprite, const String &frame, float time, Color color)
{
    int width = m_Layout.right - m_Layout.left;
    int height = m_Layout.bottom - m_Layout.top;
    renderer->PushColor();
    color.a = 255;
    renderer->SetColor(color);
    renderer->FillRect(0, 0, width, height);
    renderer->SetColor(Color::WHITE);
    sprite->PaintFrame(frame, width / 2, height / 2, 0);
    color.a = (unsigned char)(255 - (int)LogoOpacity(time));
    renderer->SetColor(color);
    renderer->FillRect(0, 0, width, height);
    renderer->PopColor();
}

// 0x40f6c4: only white once the logo is over
void LogoPage::OnPaint(Renderer *renderer, Appearance *)
{
    if (m_fTime < LOGO_TIME) {
        PaintLogo(renderer, m_pLogo, String("namco"), m_fTime, Color::WHITE);
        return;
    }
    renderer->PushColor();
    renderer->SetColor(Color::WHITE);
    renderer->FillRect(0, 0, m_Layout.right - m_Layout.left, m_Layout.bottom - m_Layout.top);
    renderer->PopColor();
}
