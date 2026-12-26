// TitlePage, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/TitlePage.h"
#include "Game/AttractPresentationPage.h"
#include "Game/EULAPopupPage.h"
#include "Game/GamePage.h"
#include "Game/MenuMainPage.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "NamcoWorks/Grin/LayeredWidget.h"
#include "NamcoWorks/Grin/Layers/ImageLayer.h"
#include "NamcoWorks/Grin/Standard/RichTextWidget.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorks/System/Input/TouchOutputEvent.h"
#include "NamcoWorks/System/Kernel/Root.h"
#include "NamcoWorks/System/Text/TextManager.h"
#include "Platform/JavaBridge.h"

using NamcoWorks::Grin::Layers::ImageLayer;
using NamcoWorks::Grin::Layers::Layer;
using NamcoWorks::Grin::Standard::RichTextWidget;
using NamcoWorks::System::Importers::Momonga::MomongaSprite;
using NamcoWorks::System::Kernel::Root;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;
using NamcoWorks::System::Text::TextManager;
using NamcoWorks::System::Text::TextRenderer;
using NamcoWorksApi::Types::nwRectT;
using NamcoWorksApi::Types::String;

ClassDesc *TitlePage::CD;

// 0x3d8648: the first time, the page asking to agree to the terms comes over this one
TitlePage::TitlePage() : m_pContinue(nullptr), m_nTime(0), m_bFirstUpdate(false)
{
    SetSuportsAds(false);
    if (!PacManTEWindow::GetInstance()->GetEulaPopupSeen())
        PacManTEWindow::GetInstance()->GetGameInstance()->SetAndLoadModalPage(new EULAPopupPage());
}

// 0x3d8820
TitlePage::~TitlePage()
{
}

// 0x3d87dc
void *TitlePage::InstantiateClass()
{
    return new TitlePage();
}

// 0x2b3e08
ClassDesc *TitlePage::GetCD()
{
    return CD;
}

// 0x363b4c
bool TitlePage::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x35418c
bool TitlePage::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// part of OnPageLoaded in the game: with a controller, the text names its button instead of a tap
RichTextWidget *TitlePage::MakeContinueText(const nwRectT<int> &rect)
{
    String key("TITLE_PAGE_CONTINUE");
    if (JavaCallback_isAnyControllerConnected()) {
        key = "TITLE_PAGE_CONTINUE_CONTROLLER";
        TextManager *texts = TextManager::m_pKernelModuleInst;
        if (texts != nullptr) {
            String word("$CONTINUE_BTN$");
            texts->replaceSpecialWord(word, *texts->GetString(String("CONTINUE_BTN_A")));
        }
    }
    return CreateStandardRichTextWidgetWithKey(key, rect, String("TOURNAMENT_NAME_TEXT_SETTINGS"), TextRenderer::TRHALLIGN_CENTER);
}

// 0x3fe128: the copyright at the bottom of the border, the logo as large as fits above it, and the text to continue
// between them. A wide page has the logo on the left and both texts on its right.
void TitlePage::OnPageLoaded()
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    SetBackgroundType(BACKGROUND_TITLE);
    Layer *borderLeft = m_pBackground->GetLayer("BORDER_CENTER_LEFT", 0);
    Layer *borderRight = m_pBackground->GetLayer("BORDER_CENTER_RIGHT", 0);
    Layer *borderTop = m_pBackground->GetLayer("BORDER_TOP_CENTER_LEFT", 0);
    Layer *borderBottom = m_pBackground->GetLayer("BORDER_BOTTOM_CENTER_LEFT", 0);
    int left = borderLeft->GetPosX() + borderLeft->GetWidth();
    int right = borderRight->GetPosX();
    int top = borderTop->GetPosY() + borderTop->GetHeight();
    int bottom = borderBottom->GetPosY();
    bool wide = m_Layout.bottom - m_Layout.top < m_Layout.right - m_Layout.left;

    // the space for the logo, and the sides of the texts (the right one is a width in the game, too)
    MomongaSprite *gameTitle = window->GetPooledSprite(ResourcesPool::SPRITE_GAME_TITLE);
    int logoWidth = right - left;
    int logoHeight = bottom - top;
    int textLeft = left;
    int textRight = right - left;
    if (wide) {
        MomongaSprite *namcoTitle = window->GetPooledSprite(ResourcesPool::SPRITE_NAMCO_TITLE);
        int namcoWidth = namcoTitle->m_pModuleWidth[namcoTitle->GetModuleByName("namco_title")];
        logoWidth = logoWidth - (namcoWidth / 8) * 2 - namcoWidth;
        logoHeight = logoHeight - gameTitle->m_pModuleHeight[gameTitle->GetModuleByName("MENU_GAME_TITLE_LITE")];
        textLeft = left + logoWidth;
        textRight = right - textLeft;
    }

    RichTextWidget *copyright = CreateStandardRichTextWidgetWithKey(String("TITLE_PAGE_COPYRIGHT_FULL"),
        nwRectT<int>(textLeft, 0, textRight, 1), String("HELP_TEXT_SETTINGS"), TextRenderer::TRHALLIGN_CENTER);
    int copyrightHeight = copyright->m_Layout.bottom - copyright->m_Layout.top;
    copyright->SetPosition(copyright->m_Layout.left, top + logoHeight - copyrightHeight);
    copyright->SetParent(m_pBackground);

    int spread = wide ? logoWidth / 2 : 0;
    m_pContinue = MakeContinueText(nwRectT<int>(textLeft - spread, 0, textRight + spread, 1));
    int continueHeight = m_pContinue->m_Layout.bottom - m_pContinue->m_Layout.top;

    int logoTop = top;
    if (!wide) {
        logoHeight = logoHeight - (copyrightHeight + continueHeight) - GetMenuItemsDistance();
        logoTop = top + GetMenuItemsDistance() / 2;
    }
    int trademark = gameTitle->GetModuleByName("MENU_GAME_TITLE_TRADEMARK");
    if (0 <= trademark)
        logoWidth = logoWidth - gameTitle->m_pModuleWidth[trademark];
    ImageLayer *logo = AddImageLayerToBackground(window->GetPooledSprite(ResourcesPool::SPRITE_REG_WALL), "reg_wall");
    float scale = (float)logoWidth / (float)logo->GetWidth();
    if ((float)logoHeight / (float)logo->GetHeight() <= scale)
        scale = (float)logoHeight / (float)logo->GetHeight();
    int scaledWidth = (int)((float)logo->GetWidth() * scale);
    int scaledHeight = (int)((float)logo->GetHeight() * scale);
    logo->SetPaintMode(1);
    logo->SetPos(left + logoWidth / 2 - scaledWidth / 2, logoTop + (logoHeight - scaledHeight) / 3);
    logo->SetSize(scaledWidth, scaledHeight);
    int logoBottom = logo->GetPosY() + logo->GetHeight();
    if (0 <= trademark) {
        ImageLayer *mark = AddImageLayerToBackground(gameTitle, "MENU_GAME_TITLE_TRADEMARK");
        mark->SetPos(logo->GetPosX() + logo->GetWidth(), (int)((float)logoBottom - (float)mark->GetHeight() * 2.5f));
    }

    // halfway between the logo and the copyright, or right above the copyright when that is higher
    int above = wide ? top : logoBottom;
    int copyrightTop = copyright->m_Layout.top;
    int halfway = above + (copyrightTop - above) / 2 - continueHeight / 2;
    int lowest = copyrightTop - continueHeight;
    m_pContinue->SetPosition(m_pContinue->m_Layout.left, halfway <= lowest ? halfway : lowest);
    m_pContinue->SetParent(m_pBackground);

    m_nTime = 0;
    m_bFirstUpdate = true;
    CustomMenuPage::OnPageLoaded();
}

// 0x3d563c: blinks the text. After 15 seconds the game shows a page about its features, once the player has agreed to
// the terms; until then the time starts again.
int TitlePage::OnUpdate(long long ticks)
{
    CustomMenuPage::OnUpdate(ticks);
    if (m_bFirstUpdate) {
        m_bFirstUpdate = false;
        return 0;
    }
    if (ticks < 250)
        m_nTime = m_nTime + ticks;
    m_pContinue->SetVisible((m_nTime / 1000) % 2 == 0);
    if (15000 < m_nTime) {
        if (PacManTEWindow::GetInstance()->GetEulaPopupSeen())
            DoAction(ACTION_ATTRACT);
        else
            m_nTime = 0;
    }
    return 0;
}

// 0x2ebec0
bool TitlePage::OnTouch(TouchOutputEvent *event)
{
    if (event->m_eType == 1)
        DoAction(ACTION_CONTINUE);
    CustomMenuPage::OnTouch(event);
    return true;
}

// 0x432f74: on to the main menu, or to the game that was left unfinished; back out of the game; or, after a while, to the page
// about its features
void TitlePage::DoAction(unsigned int action)
{
    if (action == ACTION_BACK) {
        Root::Shutdown(false);
    } else if (action == ACTION_CONTINUE) {
        PacManTEWindow *window = PacManTEWindow::GetInstance();
        window->m_b6c2 = false;
        if (GamePage::GoOnWithStoredGame())
            return;
        window->GetGameInstance()->ClearPageHistory();
        window->GetGameInstance()->SetPage(new MenuMainPage(), false);
    } else if (action == ACTION_ATTRACT) {
        PacManTEWindow::GetInstance()->GetGameInstance()->SetPage(new AttractPresentationPage(), false);
    }
}
