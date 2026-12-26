// Windows versions of the functions libfmk.so used to call into its Java side (com.namco.namcoworks.mainRenderer and
// friends). Each one does what the Java method did in Ms. PAC-MAN 2.6.0 for Android; where the Java side did nothing,
// or the method or class is missing from the .apk, the function does nothing here either.
// The functions that were already empty in libfmk.so itself are rewritten as they are.
// Strings returned to the engine are malloc'd copies, as JavaCallStaticMethodByObject_string made them.
#pragma once

// ---- set up by the window layer
extern void (*g_pfnNativeDestroy)();        // mainRenderer.nativeDestroy, called by appDestroy(false)
extern void (*g_pfnRateAppAnswer)(int);     // PromptRateMe's buttons: 0 now, 1 later, 2 never
extern bool g_bExitRequested;               // set by ExitApplication (Activity.finish)
extern bool g_bHidControllerConnected;      // NwInputControllerLib.isHidControllerConnected()

// ---- application
void appDestroy(bool closedFromNative);
void ExitApplication();
void SetSleepMode(bool sleepEnabled);
char *GetUDID();
char *GetBuildVersion();
char *GetAppPackageName();
void JavaCallback_DestroyApp(bool closedFromNative);
char *JavaCallback_GetDeviceName();
char *JavaCallback_GetInternalPath();
int JavaCallback_CreateFolder(const char *path, const char *name);
void JavaCallback_DeleteFolders();
void JavaCallback_CanRotate(bool canRotate);
int JavaCallback_GetOrientation();
void JavaCallback_GoToMarketGamePage();
void JavaCallback_PopInstallQuestion();
void JavaCallback_Launch_Link(const char *url);
void JavaCallback_DoEmailLaunch(const char *address, const char *subject);
void JavaCallback_PromptRateMe(const char *message, const char *title, const char *rateNow, const char *later, const char *never);
void JavaCallback_SetVibrate(int milliseconds);
bool JavaCallback_getNetworkCurrentStatus();
char *JavaCallback_GetDownloadPath();
void JavaCallback_GetDeviceId();
void JavaCallback_DoPhoneCall();
int JavaCallback_CanDoPhoneCall();
void JavaCallback_InitMsaLib(const char *first, const char *second, const char *third);

// ---- game controllers (MOGA / HID, controller number 3)
bool JavaCallback_isControllerConnected(int controller);
bool JavaCallback_isAnyControllerConnected();
void JavaCallback_forceSendControllerStateChanged();

// ---- audio (every Java method here was empty: the game plays its sounds through FMOD)
void JavaCallback_SetNbOfSounds(int count);
bool JavaCallback_LoadAudio(const char *name);
void JavaCallback_ReleaseAudio(const char *name);
void JavaCallback_AudioPlay(const char *name, bool loop);
void JavaCallback_AudioStop(const char *name);
void JavaCallback_AudioPause(const char *name);
void JavaCallback_AudioResume(const char *name);
int JavaCallback_AudioIsPlaying();
void JavaCallback_AudioSetAndApplyVolume(const char *name, int volume, bool music);
void JavaCallback_SetAudioPosition(const char *name, long long position);

// ---- saved settings of older versions (com.namco.game.recovery.PreferenceManager), read-only
bool JavaCallback_SharedPreferences_Exists(const char *file);
bool JavaCallback_SharedPreferences_GetBool(const char *file, const char *key, const bool *defaultValue);
int JavaCallback_SharedPreferences_GetInt(const char *file, const char *key, const int *defaultValue);
char *JavaCallback_SharedPreferences_GetString(const char *file, const char *key, const char *defaultValue);

// ---- Facebook and Twitter (their Java classes are not in the .apk)
void JavaCallback_Facebook_App_Init(const char *a, const char *b, const char *c, const char *d);
void JavaCallback_Facebook_Login();
void JavaCallback_Facebook_Logout();
bool JavaCallback_Facebook_IsLoggedIn();
char *JavaCallback_Facebook_GetFirstName();
char *JavaCallback_Facebook_GetLastName();
void JavaCallback_Facebook_Set_Action_Link(const char *name, const char *link);
void JavaCallback_Facebook_Post(const char *a, const char *b, const char *c, const char *d);
void JavaCallback_Facebook_Send_Request(const char *message, bool toAll);
void JavaCallback_Facebook_GetFriendsListRequest();
void JavaCallback_Twitter_App_Init(const char *key, const char *secret);
void JavaCallback_Tweet(const char *text);
void JavaCallback_GetFriendsList();

// ---- already empty in libfmk.so
void JavaCallback_Flurry_Init();
void JavaCallback_Flurry_LogEvent();
void JavaCallback_Flurry_LogEventTimed();
void JavaCallback_Flurry_EndEventTimed();
void JavaCallback_Flurry_LogEventWithParameters();
void JavaCallback_Flurry_EndEventTimedWithParameters();
void JavaCallback_OpenFeint_Init();
void JavaCallback_OpenFeint_LaunchDashboard();
void JavaCallback_OpenFeint_PostAchievementProgress();
void JavaCallback_AnchorsNamcoBar();
void JavaCallback_SetAdvertVisible();
int JavaCallback_GetAdBarHeight();
void JavaCallback_initNLT();
void JavaCallback_initNAB();
void JavaCallback_initNAW();
void JavaCallback_initNPN();
int JavaCallback_DidResumeFromNAW();
void JavaCallback_AlertWindowStart();
void JavaCallback_AlertWindowCancelRequest();
int JavaCallback_LiveTuningBusy();
void JavaCallback_LiveTuningSetDownloadLocation();
int JavaCallback_LiveTuningCheckSDCardState();
void JavaCallback_LiveTuningMoveToInternalMemory();
void JavaCallback_LiveTuningStart();
long long JavaCallback_LiveTuningGetTotalSize();
void JavaCallback_LiveTuningStartDownload();
void JavaCallback_LiveTuningStopDownload();
char *JavaCallback_LiveTuningFolder();

// ---- in-app purchases: libfmk.so logs each call and ignores it
void JavaCallback_InitNwIAPManager();
void JavaCallback_InitIAPManager();
void JavaCallback_RequestProduct();
void JavaCallback_CheckProductsState();
void JavaCallback_GetPricingInfo();
char *JavaCallback_GetOrderID();
char *JavaCallback_GetMarketCurrency();
