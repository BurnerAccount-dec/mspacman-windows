// PacManTEWindow (libfmk.so, arm64): the game's main window, over the whole desktop. It holds the pages, the
// resource pool and the game's saved state, and is what the rest of the game asks for them (GetInstance).
// So far it has what start-up needs: the texts' language, the resource pool with its loading thread, the first page,
// updating, painting and closing.
#pragma once
#include "Game/ResourcesPool.h"
#include "Game/SaveGame.h"
#include "NamcoWorks/Grin/Standard/Window.h"
#include <atomic>

class CustomMenuTextAppearance;
class PacManTEAPP;

namespace NamcoWorks { namespace System { namespace Importers { class ImageData; namespace Momonga { class MomongaSprite; } } } }

class CBridge;
class CProgressData;
class CStageData;
class SoundLoader;

// GetControlMode's
enum {
    CONTROL_SWIPE = 0,
    CONTROL_JOYSTICK = 2        // and its position: 2 left, 3 centre, 4 right
};

// GetCurrentGameMode's
enum {
    GAME_MODE_CLASSIC = 0,
    GAME_MODE_EMBEDDED = 2      // a maze of the other packs
};

// GetSavedGameState's: what a game that was left unfinished goes on with
enum {
    GAME_STATE_NONE = 0,
    GAME_STATE_PLAYING = 1,
    GAME_STATE_CONTINUE = 2,    // the question about going on
    GAME_STATE_WON = 3          // the congratulations
};

class PacManTEWindow : public NamcoWorks::Grin::Standard::Window
{
public:
    PacManTEAPP *m_pGame;                                   // 0x630
    bool m_bWasTouchLastInput;                              // 0x668: a touch, not a key or a controller
    bool m_bRefreshPages;                                   // 0x669: every menu page is made again in the next update
    NamcoWorksApi::Types::String m_sTextPack;               // 0x678: the texts' language, "EN" or "JP"
    bool m_bStarted;                                        // 0x6a9: updated since it was initialized
    bool m_b6c2;                                            // 0x6c2: true until the title page is left
    bool m_b6c3;                                            // 0x6c3: cleared by going back to any page but the game's
    bool m_bSkipPaint;                                      // 0x6c8: not painted once, after the renderer was lost
    ResourcesPool *m_pResourcesPool;                        // 0x6d0
    int m_nGameMode;                                        // 0x6cc
    CProgressData *m_pProgressData;                         // 0x658
    CStageData *m_pStageData;                               // the game keeps these four only in themselves
    CBridge *m_pBridge;
    SoundLoader *m_pSoundLoader;
    SaveGame *m_pSaveGame;                                  // 0x6d8
    GameSaveStruct m_SaveData;                              // 0x6e0
    std::atomic<int> m_nLoadedResources;                            // 0x264c: counted up by the loading thread
    int m_nTotalResources;                                  // 0x2650: the pool's, and one for the sounds
    int m_nControlMode;                                     // 0x2654: the one in use
    bool m_bHiddenFirstMaze;                                // 0x26a0: set by a touch on the page about the features
    bool m_bInitialized;                                    // 0x2655
    std::atomic<bool> m_bUpdateFontTextures;                        // 0x2658: the fonts' pages have new characters
    NamcoWorksApi::Types::Array<NamcoWorksApi::Types::String> m_StringsNotToLoad;   // 0x2660: texts never drawn
    CustomMenuTextAppearance *m_pListAppearance;            // 0x2690: the lists' of buttons, made by the first one
    bool m_bConnected;                                      // 0x26af: the network, as the page on screen knows it

    static PacManTEWindow *m_pSelfReference;
    static const char *m_szSaveFile;                        // the name of the saved state's file
    static std::atomic<bool> m_bShouldShutDown;             // stops the loading thread
    static bool m_bSplashEnded;                             // true from the start in this version
    static bool m_bIsInputControllerConnected;
    static bool m_bHideGraphicsForTouchControllers;
    static bool m_bIgnoreInputActionBack;
    static NamcoWorks::System::Reflection::ClassDesc *CD;

    PacManTEWindow();
    ~PacManTEWindow() override;
    static void *InstantiateClass();
    NamcoWorks::System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(NamcoWorks::System::Reflection::ClassDesc *desc) override;
    int OnUpdate(long long ticks) override;
    void Paint(NamcoWorks::System::Rendering::Renderer *renderer, NamcoWorks::Grin::Appearance *appearance) override;
    void OnResize() override;
    void OnParentResized() override;

    static PacManTEWindow *GetInstance();
    void setPacManAppInstance(PacManTEAPP *game);
    PacManTEAPP *GetGameInstance();

    void InitPacManTEWindowCritical();
    void InitPacManTEWindowOnLoading();
    void CreateStringsNotToLoad();
    void ReplaceSpecialWords();
    NamcoWorksApi::Types::String DeviceSettingsToTextPackId();
    static void Resume();
    static void Suspend();
    static void SaveGameDate();
    static void ContextDestroyed();
    static void StopThreadAndDestroy();

    void InitResourcesLoading();
    static void LoadResources(void *);
    int GetLoadedResourcesCounter();
    int GetResourcesTotalCounter();
    NamcoWorks::System::Resources::ResourceItem *GetPooledResource(int id, int type);
    NamcoWorks::System::Importers::Momonga::MomongaSprite *GetPooledSprite(int id);
    NamcoWorks::System::Importers::Momonga::MomongaSprite *GetPooledSpriteCustomSized(int id, int width, int height);
    NamcoWorks::System::Importers::ImageData *GetPooledImage(int id);
    NamcoWorks::System::Importers::ImageData *GetPooledImageCustomSized(int id, int width, int height);
    NamcoWorks::System::Importers::Font *GetPooledResourceFont(int id);
    NamcoWorksApi::Types::String GetPooledResourceName(int id);
    NamcoWorksApi::Types::String GetPooledResourceSafeFontName(int id);

    static float GetScreenScale();
    static bool GetSplashEnded();
    static void SetSplashEnded();
    bool GetEulaPopupSeen();
    void SetEulaPopupSeen();
    int GetSavedGameState();
    void SetSavedGameState(int state);
    int GetSoundMode();
    void SetSoundMode(int mode);
    int GetControlMode();
    void SetControlMode(int mode);
    int GetJoystickPosition();
    void SetJoystickPosition(int position);
    int GetSwipeMode();
    void SetSwipeMode(int mode);
    int GetSwipeSensitivity();
    static unsigned short EncodeValue(unsigned short value);
    static unsigned short DecodeValue(unsigned short value);
    int GetDifficultyMode();
    void SetDifficultyMode(int mode);
    unsigned short GetCurrentLevel();
    void SetCurrentLevel(unsigned short level);
    unsigned short GetMaxUnlockedLevel();
    void SetMaxUnlockedLevel(unsigned short level);
    int GetCurrentGameMode();
    void SetCurrentGameMode(int mode);
    void SaveLastGameType();
    void SetLastPlayedEmbeddedID(int id);
    void SetLastTournamentPlayType(int type);
    bool GetClassicTutorialShown();
    void SetClassicTutorialShown(bool shown);
    bool WasTouchLastInput();
    void SetWasTouchLastInput(bool touch);
    bool IsConnectedToNetwork();
    static bool IsDuringGameplay();
    static bool IsAchievmentNotificationShowing();
};
