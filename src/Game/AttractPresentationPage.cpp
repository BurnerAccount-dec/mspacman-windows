// AttractPresentationPage, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/AttractPresentationPage.h"
#include "Game/CBridge.h"
#include "Game/GamePage.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "NamcoWorks/Grin/LayeredWidget.h"
#include "NamcoWorks/Grin/Layers/ColorLayer.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorks/System/Input/TouchOutputEvent.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorks/System/Rendering/Renderer.h"

using NamcoWorks::Grin::Appearance;
using NamcoWorks::Grin::LayeredWidget;
using NamcoWorks::Grin::Layers::ColorLayer;
using NamcoWorks::System::Importers::Momonga::MomongaSprite;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;
using NamcoWorks::System::Rendering::Renderer;
using NamcoWorksApi::Types::Color;

enum { TICK = 40, LAST_HIDDEN_FRAME = 20 };

ClassDesc *AttractPresentationPage::CD;

// 0x3d47a4
AttractPresentationPage::AttractPresentationPage() : m_nTime(0), m_bFirstUpdate(true), m_nWidth(0), m_nLeft(0), m_bOver(false)
{
    SetSuportsAds(false);
    PacManTEWindow::GetInstance()->m_bHiddenFirstMaze = false;
}

// 0x3d4888
AttractPresentationPage::~AttractPresentationPage()
{
}

// 0x3d4844
void *AttractPresentationPage::InstantiateClass()
{
    return new AttractPresentationPage();
}

// 0x2b39f8
ClassDesc *AttractPresentationPage::GetCD()
{
    return CD;
}

// 0x364620
bool AttractPresentationPage::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x354dec
bool AttractPresentationPage::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x3f9740, with SetPresentationBackground (0x3f9620): on black, which is as wide as the game's in a wide page
void AttractPresentationPage::OnPageLoaded()
{
    CBridge *bridge = CBridge::GetInstance();
    int width = m_Layout.right - m_Layout.left;
    int height = m_Layout.bottom - m_Layout.top;
    bridge->InitBridge(width, height);
    m_bFirstUpdate = true;
    m_nLeft = 0;
    m_nWidth = width;
    if (height < width) {
        SetBackgroundType(BACKGROUND_GAMEPLAY);
        m_nLeft = bridge->m_LeftControls.right;
        m_nWidth = bridge->m_RightControls.left - m_nLeft;
    }
    LayeredWidget *back = new LayeredWidget("LayeredWidget");
    back->SetReceiveInput(false);
    back->SetLayout(m_nLeft, 0, m_nWidth, height);
    back->SetParent(this);
    ColorLayer *black = new ColorLayer(Color((int)0xff000000));
    black->SetPos(0, 0);
    black->SetSize(m_nWidth, height);
    back->AddLayer(black, 0);
    CustomMenuPage::OnPageLoaded();
}

// 0x3d5328: once through, and then the game plays by itself
int AttractPresentationPage::OnUpdate(long long ticks)
{
    CustomMenuPage::OnUpdate(ticks);
    if (m_bFirstUpdate) {
        m_bFirstUpdate = false;
        return 0;
    }
    if (250 <= ticks || m_bOver)
        return 0;
    m_nTime = m_nTime + ticks;
    MomongaSprite *sprite = CBridge::GetInstance()->m_pObjects;
    if (sprite->GetAnimTicks(sprite->GetAnimationByName("ATTRACT_SCREEN")) * TICK <= m_nTime) {
        m_bOver = true;
        DoAction(ACTION_CONTINUE);
    }
    return 0;
}

// 0x40d1f4
void AttractPresentationPage::OnPostPaint(Renderer *renderer, Appearance *appearance)
{
    CustomMenuPage::OnPostPaint(renderer, appearance);
    MomongaSprite *sprite = CBridge::GetInstance()->m_pObjects;
    int height = m_Layout.bottom - m_Layout.top;
    int screen = sprite->GetAnimationByName("ATTRACT_SCREEN");
    int frame = sprite->GetAnimationByName("ATTRACT_FRAME");
    int time = (int)(m_nTime / TICK);
    renderer->PushClipState();
    renderer->SetClip(m_nLeft, 0, m_nWidth, height, true);
    if (time < sprite->GetAnimTicks(screen))
        sprite->PaintAnimFrame(screen, sprite->GetAnimFrameFromTick(screen, time), m_nLeft + m_nWidth / 2, height / 2, 0);
    sprite->PaintAnimFrame(frame, sprite->GetAnimFrameFromTick(frame, time % sprite->GetAnimTicks(frame)), m_nLeft + m_nWidth / 2, height / 2, 0);
    renderer->PopClipState();
}

// 0x2fdbc4: a touch leads back. One that comes early enough changes the first stage's maze for the hidden one.
bool AttractPresentationPage::OnTouch(TouchOutputEvent *event)
{
    if (event->m_eType == 1 && !m_bOver) {
        MomongaSprite *sprite = CBridge::GetInstance()->m_pObjects;
        int frame = sprite->GetAnimFrameFromTick(sprite->GetAnimationByName("ATTRACT_SCREEN"), (int)(m_nTime / TICK));
        PacManTEWindow::GetInstance()->m_bHiddenFirstMaze = frame < LAST_HIDDEN_FRAME;
        Leave();
    }
    return true;
}

// no function of its own in the game: any key leads back
void AttractPresentationPage::ProcessInputEvent(int)
{
    Leave();
}

// no function of its own in the game: once
void AttractPresentationPage::Leave()
{
    if (m_bOver)
        return;
    m_bOver = true;
    DoAction(ACTION_BACK);
}

// 0x432410
void AttractPresentationPage::DoAction(unsigned int action)
{
    PacManTEAPP *game = PacManTEWindow::GetInstance()->GetGameInstance();
    if (action == ACTION_CONTINUE)
        game->SetPage(new GamePage(GamePage::KIND_DEMO), false);
    else if (action == ACTION_BACK)
        game->DoBackFromPage(this, false);
}
