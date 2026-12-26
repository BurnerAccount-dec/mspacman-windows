// PacManTEWindow, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/PacManTEWindow.h"
#include "Game/Achievements.h"
#include "Game/AttractPresentationPage.h"
#include "Game/CBridge.h"
#include "Game/CProgressData.h"
#include "Game/CStageData.h"
#include "Game/CustomMenuPage.h"
#include "Game/CustomMenuScrollableContainer.h"
#include "Game/LogoPage.h"
#include "Game/PacManTEAPP.h"
#include "Game/SoundLoader.h"
#include "NamcoWorks/Grin/Desktop.h"
#include "NamcoWorks/Grin/ElasticScroller.h"
#include "NamcoWorks/System/Configuration/DeviceProfile.h"
#include "NamcoWorks/System/Importers/Font.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorks/System/Kernel/Root.h"
#include "NamcoWorks/System/Resources/ResourceItem.h"
#include "NamcoWorks/System/Text/TextManager.h"
#include "NamcoWorksApi/Math/Utils.h"
#include "NamcoWorksApi/Threads/KrnThreadManager.h"
#include "NamcoWorksApi/Time/HighResTimer.h"
#include "Platform/JavaBridge.h"
#include "Platform/Log.h"
#include <cstdlib>

using NamcoWorks::Grin::Appearance;
using NamcoWorks::Grin::Desktop;
using NamcoWorks::Grin::Standard::Window;
using NamcoWorks::System::Configuration::DeviceProfile;
using NamcoWorks::System::Importers::Font;
using NamcoWorks::System::Importers::FontTtf;
using NamcoWorks::System::Kernel::Root;
using NamcoWorks::System::Reflection::ClassDesc;
using NamcoWorks::System::Reflection::ClassLibrary;
using NamcoWorks::System::Rendering::Renderer;
using NamcoWorks::System::Resources::ResourceItem;
using NamcoWorks::System::Text::TextManager;
using NamcoWorksApi::Threads::KrnThreadManager;
using NamcoWorksApi::Types::Array;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::StringUTF8;

PacManTEWindow *PacManTEWindow::m_pSelfReference;
std::atomic<bool> PacManTEWindow::m_bShouldShutDown;
bool PacManTEWindow::m_bSplashEnded = true;
bool PacManTEWindow::m_bIsInputControllerConnected;
bool PacManTEWindow::m_bHideGraphicsForTouchControllers;
bool PacManTEWindow::m_bIgnoreInputActionBack;
const char *PacManTEWindow::m_szSaveFile = "pacman.sav";
ClassDesc *PacManTEWindow::CD;

// 0x421ff0
PacManTEWindow::PacManTEWindow()
    : Window("Window"), m_pGame(nullptr), m_bWasTouchLastInput(true), m_bRefreshPages(false), m_bStarted(false),
      m_b6c2(true), m_b6c3(false), m_bSkipPaint(false), m_pResourcesPool(nullptr), m_nGameMode(GAME_MODE_CLASSIC),
      m_pProgressData(nullptr), m_pStageData(nullptr), m_pBridge(nullptr), m_pSoundLoader(nullptr), m_pSaveGame(nullptr),
            m_nLoadedResources(0), m_nTotalResources(0), m_nControlMode(CONTROL_SWIPE), m_bHiddenFirstMaze(false), m_bInitialized(false), m_bUpdateFontTextures(false), m_pListAppearance(nullptr),
      m_bConnected(false)
{
    m_bShouldShutDown = false;
    m_pSelfReference = this;
    Desktop::m_pInstance->SetFullScreen(this, true);
    SetClientOffsets(0, 0, 0, 0);
    SetParent(Desktop::m_pInstance);
    SetCaption(StringUTF8(GetDescription()));
    CreateStringsNotToLoad();
    NamcoWorks::Grin::ElasticScroller::m_nAutohideDuration = 20;
    m_bConnected = IsConnectedToNetwork();
}

// 0x41f8ec
PacManTEWindow::~PacManTEWindow()
{
    delete m_pListAppearance;
    SaveGameDate();
    delete m_pSaveGame;
    delete m_pBridge;
    delete m_pSoundLoader;
    delete m_pStageData;
    delete m_pProgressData;
    delete m_pResourcesPool;
    m_pSelfReference = nullptr;
}

// 0x422330
void *PacManTEWindow::InstantiateClass()
{
    return new PacManTEWindow();
}

// 0x2b4010
ClassDesc *PacManTEWindow::GetCD()
{
    return CD;
}

// 0x3649b0
bool PacManTEWindow::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x356188
bool PacManTEWindow::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x2c88f4
PacManTEWindow *PacManTEWindow::GetInstance()
{
    return m_pSelfReference;
}

// 0x2c8808
void PacManTEWindow::setPacManAppInstance(PacManTEAPP *game)
{
    m_pGame = game;
}

// 0x2c88ec
PacManTEAPP *PacManTEWindow::GetGameInstance()
{
    return m_pGame;
}

// ---------------------------------------------------------------- start-up

// 0x381314: texts that are settings or were for sharing online, whose characters the fonts need not have
void PacManTEWindow::CreateStringsNotToLoad()
{
    static const char *const keys[] = {
        "BUTTON_TEXT_SETTINGS",
        "MENU_TITLE_SETTINGS",
        "MENU_TITLE_AUX_BLUE_SETTINGS",
        "HELP_TEXT_SETTINGS",
        "HELP_YELLOW_TEXT_SETTINGS",
        "REG_WALL_TEXT_SETTINGS",
        "TOURNAMENT_NAME_TEXT_SETTINGS",
        "SHARE_FB_SCORE_CLASSIC",
        "SHARE_FB_SCORE_ONE_ACHIEV_CLASSIC",
        "SHARE_FB_SCORE_TWO_ACHIEV_CLASSIC",
        "SHARE_FB_SCORE_MORE_ACHIEV_CLASSIC",
        "SHARE_FB_ONE_ACHIEV_CLASSIC",
        "SHARE_FB_TWO_ACHIEV_CLASSIC",
        "SHARE_FB_MORE_ACHIEV_CLASSIC",
        "SHARE_FB_SCORE_TOURNAMENT",
        "SHARE_FB_SCORE_ONE_ACHIEV_TOURNAMENT",
        "SHARE_FB_SCORE_TWO_ACHIEV_TOURNAMENT",
        "SHARE_FB_SCORE_MORE_ACHIEV_TOURNAMENT",
        "SHARE_FB_ONE_ACHIEV_TOURNAMENT",
        "SHARE_FB_TWO_ACHIEV_TOURNAMENT",
        "SHARE_FB_MORE_ACHIEV_TOURNAMENT",
        "SHARE_TWITTER_HIGH_SCORE_CLASSIC",
        "SHARE_TWITTER_SCORE_ONE_ACHIEV_CLASSIC",
        "SHARE_TWITTER_SCORE_MORE_ACHIEV_CLASSIC",
        "SHARE_TWITTER_ONE_ACHIEV_CLASSIC",
        "SHARE_TWITTER_MORE_ACHIEV_CLASSIC",
        "SHARE_TWITTER_HIGH_SCORE_TOURNAMENT",
        "SHARE_TWITTER_SCORE_ONE_ACHIEV_TOURNAMENT",
        "SHARE_TWITTER_SCORE_MORE_ACHIEV_TOURNAMENT",
        "SHARE_TWITTER_ONE_ACHIEV_TOURNAMENT",
        "SHARE_TWITTER_MORE_ACHIEV_TOURNAMENT",
        "MSA_YOUR_OFFLINE",
        "MSA_SERVER_DOWN",
    };
    m_StringsNotToLoad = Array<String>();
    for (const char *key : keys)
        m_StringsNotToLoad.Add(String(key));
}

// 0x42038c: what the $WORDS$ in the texts stand for: font files, sizes, the version and other texts. (The words for
// prices, web addresses, IDs and the continues left come with what they are read from.)
void PacManTEWindow::ReplaceSpecialWords()
{
    TextManager *texts = TextManager::m_pKernelModuleInst;
    if (texts == nullptr)
        return;
    texts->LoadSpecialWordsList();
    auto replace = [texts](const char *name, StringUTF8 value) {
        String word(name);
        texts->replaceSpecialWord(word, value);
    };
    replace("$VERY_SMALL_FONT_NAME$", m_pResourcesPool->GetSafeFontName(ResourcesPool::FONT_SMALL));
    replace("$MENU_BUTTON_FONT_NAME$", m_pResourcesPool->GetSafeFontName(ResourcesPool::FONT_LARGE));
    replace("$HELP_FONT_NAME$", m_pResourcesPool->GetSafeFontName(ResourcesPool::FONT_HELP));
    replace("$MENU_TITLE_FONT_NAME$", m_pResourcesPool->GetSafeFontName(ResourcesPool::FONT_TITLE));
    replace("$SMALL_TOKEN_IMAGE$", m_pResourcesPool->GetSpecificResourceName(ResourcesPool::SPRITE_MENU_ICONS));
    replace("$TOURNAMENT_NAME_SCALE$", 1.0f);
    replace("$TOURNAMENT_NAME_LEADERBOARDS_SCALE$", 1.2f);
    replace("$BUTTON_TEXT_2X_SCALE$", 2.0f);
    char *version = GetBuildVersion();
    replace("$APP_VERSION_NAME$", version);
    free(version);
    replace("$CONTINUE_TOKENS_COST$", 1);
    replace("$PLAY_TOKENS_COST$", 1);
    replace("$REG_WALL_TEXT_SCALE$", 1.4f);
    replace("$UPSELL_BONUS1$", "");
    static const char *const words[][2] = {
        { "$UPSELL_BONUS2$", "UPSELL_BONUS_TEXT2" },
        { "$UPSELL_BONUS3$", "UPSELL_BONUS_TEXT3" },
        { "$UPSELL_BONUS4$", "UPSELL_BONUS_TEXT4" },
        { "$UPSELL_BONUS5$", "UPSELL_BONUS_TEXT5" },
        { "$UPSELL_BONUS6$", "UPSELL_BONUS_TEXT6" },
        { "$UPSELL_BONUS7$", "UPSELL_BONUS_TEXT7" },
        { "$TOURNAMENT_RULES_TEXT$", "TOURNAMENT_RULES" },
        { "$HELP_ABOUT_COPYRIGHT$", "HELP_ABOUT_COPYRIGHT_FULL" },
        { "$HELPSHIFT_LINK$", "HELPSHIFT_LINK_FULL" },
        { "$SWIPE_MODE_CONTROLS_TEXT$", "HELP_SWIPE_MODE_CONTROLS_TEXT" },
        { "$PRIVACY_LINK$", "PRIVACY_LINK_TO_REPLACE" },
        { "$PRIVACY_LINK_SPLIT$", "PRIVACY_LINK_TO_REPLACE_SPLIT" },
        { "$EULA_LINK$", "EULA_LINK_TO_REPLACE_GOOGLE" },
        { "$EULA_LINK_SPLIT$", "EULA_LINK_TO_REPLACE_GOOGLE_SPLIT" },
        { "$HELP_ABOUT_EULA$", "HELP_TEXT_EULA" },
        { "$HELP_ABOUT_APP_TITLE$", "HELP_ABOUT_APP_TITLE_FULL" },
        { "$EULA_TEXT_CONSENT$", "EULA_TEXT_CONSENT" },
        { "$EULA_TEXT_ACKNOWLEDGE$", "EULA_TEXT_ACKNOWLEDGE" },
        { "$HELP_TEXT_DIFFICULTY$", "HELP_TEXT_DIFFICULTY_TEXT" },
    };
    for (const char *const *word : words)
        replace(word[0], *texts->GetString(String(word[1])));
}

// 0x33093c: the device's language in capitals; its country is only logged
String PacManTEWindow::DeviceSettingsToTextPackId()
{
    String language(DeviceProfile::GetLanguageCode());
    language.ToUpperCase();
    _nwKrnOutPrintfI("device language: %s\n", language.c_str());
    String country(DeviceProfile::GetCountryCode());
    country.ToUpperCase();
    _nwKrnOutPrintfI("device country: %s\n", country.c_str());
    return language;
}

// 0x42393c: what the first page needs: the texts, the resource pool and three of its resources. Then the logo page
// is set and the loading thread started. (The game also loads the texts of its level packs here.)
void PacManTEWindow::InitPacManTEWindowCritical()
{
    NamcoWorksApi::Math::Rand::Seed((unsigned long)NamcoWorksApi::Time::HighResTimer::GetUnixTime());
    TextManager *texts = TextManager::m_pKernelModuleInst;
    if (texts != nullptr) {
        m_sTextPack = DeviceSettingsToTextPackId();
        texts->SetDefaultLanguage(m_sTextPack.c_str());
        if (!texts->LoadDefaultLanguage()) {
            texts->SetDefaultLanguage("EN");
            texts->LoadDefaultLanguage();
        }
        m_pResourcesPool = new ResourcesPool(String("generic/resourcesPoolConfiguration.rpxml"));
        m_pResourcesPool->SetSpecificResources(m_Layout.right - m_Layout.left, m_Layout.bottom - m_Layout.top);
        String word("$HELP_FONT_NAME$");
        StringUTF8 fontName(m_pResourcesPool->GetSafeFontName(ResourcesPool::FONT_HELP));
        texts->replaceSpecialWord(word, fontName);
    }
    m_pResourcesPool->LoadResource(ResourcesPool::SPRITE_OBJECTS);
    m_pResourcesPool->LoadResource(ResourcesPool::IMAGE_LOADING_CIRCLE);
    m_pResourcesPool->LoadResource(ResourcesPool::SPRITE_NAMCO_LOGO);
    InitResourcesLoading();
    m_pGame->SetPage(new LogoPage(), false);
    InitPacManTEWindowOnLoading();
    KrnThreadManager *threads = KrnThreadManager::KernelModuleInstance();
    if (threads != nullptr)
        threads->BeginLongOperation(LoadResources, nullptr);
}

// 0x423658: the saved state, the data of the stages and the observers, and the sounds, not loaded
// yet. (The game also reads its tunable values here.)
void PacManTEWindow::InitPacManTEWindowOnLoading()
{
    if (m_bInitialized)
        return;
    m_b6c2 = true;
    m_pSaveGame = new SaveGame(String(m_szSaveFile));
    int result = m_pSaveGame->Load(&m_SaveData);
    m_nControlMode = m_SaveData.m_uControlMode;
    _nwKrnOutPrintfI("PacManTEWindow::InitPacManTEWindow: load_result=%d\n", result);
    m_SaveData.m_nSessions = m_SaveData.m_nSessions + 1;
    m_pProgressData = new CProgressData();
    m_pStageData = new CStageData();
    m_pSoundLoader = new SoundLoader();
    m_pBridge = new CBridge();
    Root::AddObserver(Resume, Root::OBSERVERS_RESUME);
    Root::AddObserver(Suspend, Root::OBSERVERS_SUSPEND);
    Root::AddObserver(ContextDestroyed, Root::OBSERVERS_RENDERER);
    m_bInitialized = true;
}

// 0x3833bc: passed on to the page on screen
void PacManTEWindow::Resume()
{
    if (m_pSelfReference == nullptr)
        return;
    NamcoWorks::Application::Page *page = m_pSelfReference->m_pGame->m_pCurrentPage;
    if (page != nullptr && page->IsKindOf(CustomMenuPage::CD))
        ((CustomMenuPage *)page)->Resume();
}

// 0x3d2f34: saves, and a game that goes on is paused. (The game also reads the file again when it resumes; it is what was saved here.)
void PacManTEWindow::Suspend()
{
    NamcoWorks::Application::Page *page = m_pSelfReference == nullptr ? nullptr : m_pSelfReference->m_pGame->m_pCurrentPage;
    if (page != nullptr && page->IsKindOf(AttractPresentationPage::CD))
        ((AttractPresentationPage *)page)->Leave();
    if (IsDuringGameplay())
        CBridge::GetInstance()->PauseGame();
    SaveGameDate();
    if (Achievements::m_pKernelModuleInst != nullptr)
        Achievements::m_pKernelModuleInst->Flush();
}

// 0x333ed4, with StoreSuspendGameData (0x2dab0c): a game that goes on is saved with the rest
void PacManTEWindow::SaveGameDate()
{
    if (m_pSelfReference == nullptr || m_pSelfReference->m_pSaveGame == nullptr)
        return;
    if (CBridge::GetInstance() != nullptr)
        CBridge::GetInstance()->StoreGame();
    m_pSelfReference->m_pSaveGame->Save(&m_pSelfReference->m_SaveData);
}

// 0x2b4278
void PacManTEWindow::ContextDestroyed()
{
    if (m_pSelfReference != nullptr)
        m_pSelfReference->m_bSkipPaint = true;
}

// 0x42c850: asks the kernel to shut down; while resources are still loading, the loading thread does when it stops
void PacManTEWindow::StopThreadAndDestroy()
{
    m_bShouldShutDown = true;
    if (m_pSelfReference == nullptr) {
        Root::Shutdown(false);
        return;
    }
    if (m_pSelfReference->GetResourcesTotalCounter() <= m_pSelfReference->GetLoadedResourcesCounter())
        Root::Shutdown(false);
}

// ---------------------------------------------------------------- resources

// 0x2ca37c: one more than the pool has, for what LoadResources does last
void PacManTEWindow::InitResourcesLoading()
{
    m_nLoadedResources = 0;
    m_nTotalResources = m_pResourcesPool->GetResourceCount() + 1;
}

// 0x42c764: the loading thread: every resource of the pool, with a rest after each while the logo is up so that it
// fades smoothly. Last come the sounds, and the words of the texts are filled in.
void PacManTEWindow::LoadResources(void *)
{
    for (int i = 0; i < GetInstance()->m_pResourcesPool->GetResourceCount(); i++) {
        if (m_bShouldShutDown)
            break;
        GetInstance()->m_pResourcesPool->LoadResource(i);
        GetInstance()->m_nLoadedResources = GetInstance()->m_nLoadedResources + 1;
        if (!LogoPage::s_bLogosFinished)
            Root::SleepThread(80);
    }
    if (m_bShouldShutDown) {
        Root::Shutdown(false);
        return;
    }
    SoundLoader::GetInstance()->LoadSounds();
    GetInstance()->ReplaceSpecialWords();
    GetInstance()->m_nLoadedResources = GetInstance()->m_nLoadedResources + 1;
}

// 0x2c93a8
int PacManTEWindow::GetLoadedResourcesCounter()
{
    return m_nLoadedResources;
}

// 0x2c93b0
int PacManTEWindow::GetResourcesTotalCounter()
{
    return m_nTotalResources;
}

// 0x36be58
ResourceItem *PacManTEWindow::GetPooledResource(int id, int type)
{
    return m_pResourcesPool->GetSpecificResource(id, type);
}

// no function of its own in the game
NamcoWorks::System::Importers::Momonga::MomongaSprite *PacManTEWindow::GetPooledSprite(int id)
{
    return (NamcoWorks::System::Importers::Momonga::MomongaSprite *)GetPooledResource(id, -1)->m_pData;
}

// no function of its own in the game
NamcoWorks::System::Importers::ImageData *PacManTEWindow::GetPooledImage(int id)
{
    return (NamcoWorks::System::Importers::ImageData *)GetPooledResource(id, -1)->m_pData;
}

// 0x36c088: a resource whose size the caller chooses, for the space it has. (The game's gives the resource item.)
NamcoWorks::System::Importers::ImageData *PacManTEWindow::GetPooledImageCustomSized(int id, int width, int height)
{
    m_pResourcesPool->SetCustomSizedSpecificResource(id, width, height);
    return (NamcoWorks::System::Importers::ImageData *)GetPooledResource(id, -1)->m_pData;
}

// the same in the game
NamcoWorks::System::Importers::Momonga::MomongaSprite *PacManTEWindow::GetPooledSpriteCustomSized(int id, int width, int height)
{
    m_pResourcesPool->SetCustomSizedSpecificResource(id, width, height);
    return GetPooledSprite(id);
}

// 0x3dbde0
Font *PacManTEWindow::GetPooledResourceFont(int id)
{
    return m_pResourcesPool->GetFont(id);
}

// 0x32bccc
String PacManTEWindow::GetPooledResourceName(int id)
{
    return m_pResourcesPool->GetSpecificResourceName(id);
}

// 0x335c88
String PacManTEWindow::GetPooledResourceSafeFontName(int id)
{
    return m_pResourcesPool->GetSafeFontName(id);
}

// ---------------------------------------------------------------- each frame

// 0x3dbde8: the fonts' new characters become textures, waiting modal pages are shown, objects to delete are deleted
// and the timed widgets are updated; then the window itself. (Saving the game comes with its saved state.)
int PacManTEWindow::OnUpdate(long long ticks)
{
    if (m_bInitialized) {
        m_bStarted = true;
        if (m_bUpdateFontTextures) {
            static const int ids[] = { ResourcesPool::FONT_LARGE, ResourcesPool::FONT_HELP, ResourcesPool::FONT_SMALL,
                                       ResourcesPool::FONT_TITLE };
            Array<Font *> done;
            for (int id : ids) {
                Font *font = GetPooledResourceFont(id);
                if (font != nullptr && font->IsKindOf(FontTtf::CD) && !done.Contains(font)) {
                    done.Add(font);
                    ((FontTtf *)font)->UpdateTextures();
                }
            }
            m_bUpdateFontTextures = false;
        }
        m_pGame->AddModalsToDesktop();
        m_pGame->FreeObjectsToDelete();
        m_pGame->UpdateTimedHoverWidgets(ticks);
        if (m_bRefreshPages) {
            m_bRefreshPages = false;
            for (int i = 0; i < GetChildren().m_nCount; i++) {
                NamcoWorks::Grin::Container *child = GetChildren()[i];
                if (child->IsKindOf(CustomMenuPage::CD))
                    ((CustomMenuPage *)child)->RefreshPage();
            }
        }
    }
    SoundLoader *sounds = SoundLoader::GetInstance();
    if (sounds != nullptr)
        sounds->PreUpdate((int)ticks);
    Window::OnUpdate(ticks);
    if (sounds != nullptr)
        sounds->PostUpdate();
    return 0;
}

// 0x414410: skipped once after the renderer was lost. (The game's other loading screen, LoadingThreadPage, is drawn
// over it here; it comes with the pages that show it.)
void PacManTEWindow::Paint(Renderer *renderer, Appearance *appearance)
{
    if (m_bSkipPaint)
        m_bSkipPaint = false;
    else
        Widget::Paint(renderer, appearance);
}

// 0x38f324: notifications are laid out for the old size, so they go
void PacManTEWindow::OnResize()
{
    if (m_bInitialized && GetParent() != nullptr && m_pGame != nullptr)
        m_pGame->RemoveTimedHoverWidgetOfType(ClassLibrary::Instance()->GetClassDesc("CustomMenuNotification"));
    LayeredWidget::OnResize();
}

// 0x38c7c8: the resources are picked again for the new size, before the window (and the pages in it) take it
void PacManTEWindow::OnParentResized()
{
    Window::OnParentResized();
    if (m_pResourcesPool != nullptr)
        m_pResourcesPool->SetSpecificResources(DeviceProfile::m_nScreenWidth, DeviceProfile::m_nScreenHeight);
    SetSize(DeviceProfile::m_nScreenWidth, DeviceProfile::m_nScreenHeight);
}

// ---------------------------------------------------------------- state

// 0x2ca218: by the screen's shorter side
float PacManTEWindow::GetScreenScale()
{
    int side = DeviceProfile::m_nScreenHeight;
    if (DeviceProfile::m_nScreenWidth < DeviceProfile::m_nScreenHeight)
        side = DeviceProfile::m_nScreenWidth;
    if (side <= 320)
        return 0.25f;
    if (side <= 640)
        return 0.5f;
    if (side <= 750)
        return 0.58f;
    if (side <= 768)
        return 0.5f;
    if (side <= 1080)
        return 0.8f;
    return 1.0f;
}

// 0x2ca204
bool PacManTEWindow::GetSplashEnded()
{
    return m_bSplashEnded;
}

// 0x2ca1f0
void PacManTEWindow::SetSplashEnded()
{
    m_bSplashEnded = true;
}

// 0x2c951c: 1 for no sound effects
int PacManTEWindow::GetSoundMode()
{
    return m_SaveData.m_uSoundMode != 0 ? 1 : 0;
}

// 0x2c9564
void PacManTEWindow::SetSoundMode(int mode)
{
    m_SaveData.m_uSoundMode = (unsigned char)mode;
}

// 0x2c9810: CONTROL_SWIPE, or CONTROL_JOYSTICK and its position
int PacManTEWindow::GetControlMode()
{
    return m_nControlMode;
}

// 0x2c9aa4
void PacManTEWindow::SetControlMode(int mode)
{
    m_SaveData.m_uControlMode = (unsigned char)mode;
    m_nControlMode = mode;
}

// 0x2c95c4: 0 left, 1 centre, 2 right
int PacManTEWindow::GetJoystickPosition()
{
    return m_SaveData.m_uJoystickPosition;
}

// 0x2c95d0
void PacManTEWindow::SetJoystickPosition(int position)
{
    m_SaveData.m_uJoystickPosition = (unsigned char)position;
}

// 0x2c9588: 0 low, 1 medium, 2 high
int PacManTEWindow::GetSwipeMode()
{
    return m_SaveData.m_uSwipeMode;
}

// 0x2c9594
void PacManTEWindow::SetSwipeMode(int mode)
{
    m_SaveData.m_uSwipeMode = (unsigned char)mode;
}

// 0x2c95a0: how far a finger moves for a swipe
int PacManTEWindow::GetSwipeSensitivity()
{
    if (m_SaveData.m_uSwipeMode == 0)
        return 30;
    return m_SaveData.m_uSwipeMode == 1 ? 17 : 13;
}

// 0x2c203c: how the saved state stores what would be worth changing in it, turned right by 3 bits
unsigned short PacManTEWindow::EncodeValue(unsigned short value)
{
    return (unsigned short)(value >> 3 | value << 13);
}

// 0x2c208c
unsigned short PacManTEWindow::DecodeValue(unsigned short value)
{
    return (unsigned short)(value >> 13 | value << 3);
}

// 0x2c9ad0: 0 easy, 1 normal, 2 original
int PacManTEWindow::GetDifficultyMode()
{
    return m_SaveData.m_uDifficulty;
}

// 0x2c9af4
void PacManTEWindow::SetDifficultyMode(int mode)
{
    m_SaveData.m_uDifficulty = (unsigned char)mode;
}

// 0x2c9ba0: encoded, and from 0, as the highest level is
unsigned short PacManTEWindow::GetCurrentLevel()
{
    return m_SaveData.m_uCurrentLevel;
}

// 0x2c9ba8
void PacManTEWindow::SetCurrentLevel(unsigned short level)
{
    m_SaveData.m_uCurrentLevel = level;
}

// 0x2c9c04
unsigned short PacManTEWindow::GetMaxUnlockedLevel()
{
    return m_SaveData.m_uMaxLevel;
}

// 0x2c9c10
void PacManTEWindow::SetMaxUnlockedLevel(unsigned short level)
{
    m_SaveData.m_uMaxLevel = level;
}

// 0x2c9fc8
int PacManTEWindow::GetCurrentGameMode()
{
    return m_nGameMode;
}

// 0x2c9fc0
void PacManTEWindow::SetCurrentGameMode(int mode)
{
    m_nGameMode = mode;
}

// parts of the start page's and the main menu's DoAction in the game, with SetSavedLastGameType (0x2c9b14): the
// difficulty, or that and 7 for a maze of the other packs
void PacManTEWindow::SaveLastGameType()
{
    m_SaveData.m_uLastGameType = (unsigned char)(m_SaveData.m_uDifficulty + (m_nGameMode == GAME_MODE_EMBEDDED ? 7 : 0));
}

// 0x2c9804: 0 for the original mazes
void PacManTEWindow::SetLastPlayedEmbeddedID(int id)
{
    m_SaveData.m_nLastEmbeddedMaze = id;
}

// 0x2c9b38: -1 for none
void PacManTEWindow::SetLastTournamentPlayType(int type)
{
    m_SaveData.m_eLastTournamentPlay = type;
}

// 0x2c95dc
bool PacManTEWindow::GetClassicTutorialShown()
{
    return m_SaveData.m_bClassicTutorialShown;
}

// 0x2c95ec
void PacManTEWindow::SetClassicTutorialShown(bool shown)
{
    m_SaveData.m_bClassicTutorialShown = shown;
}

// 0x2c9f5c
bool PacManTEWindow::GetEulaPopupSeen()
{
    return m_SaveData.m_bEulaSeen;
}

// 0x2c9f68
void PacManTEWindow::SetEulaPopupSeen()
{
    m_SaveData.m_bEulaSeen = true;
}

// 0x2c9afc: a GAME_STATE_
int PacManTEWindow::GetSavedGameState()
{
    return m_SaveData.m_uGameState;
}

// 0x2c9b04
void PacManTEWindow::SetSavedGameState(int state)
{
    m_SaveData.m_uGameState = (unsigned char)state;
}

// 0x2c9cac
bool PacManTEWindow::WasTouchLastInput()
{
    return m_bWasTouchLastInput;
}

// 0x2c9cb4
void PacManTEWindow::SetWasTouchLastInput(bool touch)
{
    m_bWasTouchLastInput = touch;
}

// 0x3d4f90: the network state the Java side last reported. (Asked to, the game also shows its "offline" page.)
bool PacManTEWindow::IsConnectedToNetwork()
{
    return JavaCallback_getNetworkCurrentStatus();
}

// 0x2c9fd8
bool PacManTEWindow::IsDuringGameplay()
{
    if (m_pSelfReference == nullptr)
        return false;
    NamcoWorks::Application::Page *page = m_pSelfReference->m_pGame->m_pCurrentPage;
    return page != nullptr && page->GetCD() == ClassLibrary::Instance()->GetClassDesc("GamePage");
}

// 0x2cc7b8
bool PacManTEWindow::IsAchievmentNotificationShowing()
{
    return Achievements::m_pKernelModuleInst != nullptr && Achievements::m_pKernelModuleInst->m_pWidget != nullptr;
}
