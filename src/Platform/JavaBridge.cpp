#include "Platform/JavaBridge.h"
#include "Platform/Log.h"
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <sys/stat.h>
#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <direct.h>
#endif

void (*g_pfnNativeDestroy)() = nullptr;
void (*g_pfnRateAppAnswer)(int) = nullptr;
bool g_bExitRequested = false;
bool g_bHidControllerConnected = false;

// mainRenderer.m_bNativeRunning
static bool s_bNativeRunning = true;

// JavaCallStaticMethodByObject_string handed back a malloc'd copy of the Java string, null for a null string
static char *CopyString(const char *text)
{
    if (text == nullptr)
        return nullptr;
    char *copy = (char *)malloc(strlen(text) + 1);
    strcpy(copy, text);
    return copy;
}

// java.io.File.mkdirs(): every missing folder along the way
static bool MakeFolders(const std::string &path)
{
    struct stat info;
    if (path.empty() || stat(path.c_str(), &info) == 0)
        return false;
    size_t cut = path.find_last_of("/\\");
    if (cut != std::string::npos && cut != 0)
        MakeFolders(path.substr(0, cut));
#ifdef _WIN32
    return _mkdir(path.c_str()) == 0;
#else
    return mkdir(path.c_str(), 0700) == 0;
#endif
}

// The app's own folder, the parent of the internal files folder (Android: /data/data/<package>)
static const std::string &PackageFolder()
{
    static std::string path;
    if (path.empty()) {
#ifdef _WIN32
        char appData[MAX_PATH];
        if (SHGetFolderPathA(nullptr, CSIDL_APPDATA, nullptr, 0, appData) != S_OK)
            appData[0] = '\0';
        path = std::string(appData) + "\\com.NamcoNetworks.MsPacMan";
#else
        const char *home = getenv("HOME");
        path = std::string(home != nullptr ? home : ".") + "/.local/share/com.NamcoNetworks.MsPacMan";
#endif
    }
    return path;
}

// Android opened market:// links in the Play Store app; here they open the same page of the Play Store website
static void OpenUrl(const std::string &url)
{
    std::string target = url;
    const char *market = "market://";
    if (target.compare(0, strlen(market), market) == 0)
        target = "https://play.google.com/store/apps/" + target.substr(strlen(market));
#ifdef _WIN32
    ShellExecuteA(nullptr, "open", target.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
#else
    _nwKrnOutPrintfI("open %s\n", target.c_str());
#endif
}

// ---------------------------------------------------------------- application

// mainRenderer.appDestroy: nativeDestroy() unless the native side closed itself, then System.exit(0)
void appDestroy(bool closedFromNative)
{
    _nwKrnOutPrintfI("appDestroy() %d\n", closedFromNative ? 1 : 0);
    if (closedFromNative)
        s_bNativeRunning = false;
    if (s_bNativeRunning) {
        if (g_pfnNativeDestroy != nullptr)
            g_pfnNativeDestroy();
    } else {
        _nwKrnOutPrintfI("closed from native (clean)\n");
    }
    exit(0);
}

void JavaCallback_DestroyApp(bool closedFromNative)
{
    appDestroy(closedFromNative);
}

// mainRenderer.ExitApplication: Activity.finish(); the window layer closes the window
void ExitApplication()
{
    _nwKrnOutPrintfI("ExitApplication()");
    g_bExitRequested = true;
}

// mainRenderer.SetSleepMode: FLAG_KEEP_SCREEN_ON while sleep is not allowed
void SetSleepMode(bool sleepEnabled)
{
    _nwKrnOutPrintfI("jni: SetSleepMode: sleepEnabled = %d \n", sleepEnabled ? 1 : 0);
    _nwKrnOutPrintfI("java: SetSleepMode: sleepEnabled = %s\n", sleepEnabled ? "true" : "false");
#ifdef _WIN32
    if (sleepEnabled)
        SetThreadExecutionState(ES_CONTINUOUS);
    else
        SetThreadExecutionState(ES_CONTINUOUS | ES_DISPLAY_REQUIRED);
#endif
}

// mainRenderer.GetUDID with m_bUseUniqueUDID false: Settings.Secure.ANDROID_ID, 16 hex digits made once per install.
// Kept in the app's folder.
char *GetUDID()
{
    static std::string id;
    if (id.empty()) {
        std::string file = PackageFolder() + "/android_id";
        FILE *in = fopen(file.c_str(), "rb");
        if (in != nullptr) {
            char text[17] = {};
            if (fread(text, 1, 16, in) == 16)
                id = text;
            fclose(in);
        }
        if (id.empty()) {
            std::random_device random;
            char text[17];
            snprintf(text, sizeof(text), "%08x%08x", (unsigned int)random(), (unsigned int)random());
            id = text;
            MakeFolders(PackageFolder());
            FILE *out = fopen(file.c_str(), "wb");
            if (out != nullptr) {
                fwrite(id.data(), 1, id.size(), out);
                fclose(out);
            }
        }
        _nwKrnOutPrintfI("GetUDID() - Secure.ANDROID_ID -> %s\n", id.c_str());
    }
    return CopyString(id.c_str());
}

// PackageInfo.versionName
char *GetBuildVersion()
{
    return CopyString("2.6.0");
}

char *GetAppPackageName()
{
    return CopyString("com.NamcoNetworks.MsPacMan");
}

// mainRenderer.JGetDeviceName: MODEL when it starts with MANUFACTURER, else "MANUFACTURER MODEL".
// Here the PC's maker and model, as its firmware reports them.
char *JavaCallback_GetDeviceName()
{
    std::string manufacturer;
    std::string model;
#ifdef _WIN32
    char text[256];
    DWORD size = sizeof(text);
    if (RegGetValueA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\BIOS", "SystemManufacturer", RRF_RT_REG_SZ, nullptr, text, &size) == ERROR_SUCCESS)
        manufacturer = text;
    size = sizeof(text);
    if (RegGetValueA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\BIOS", "SystemProductName", RRF_RT_REG_SZ, nullptr, text, &size) == ERROR_SUCCESS)
        model = text;
#endif
    if (model.compare(0, manufacturer.size(), manufacturer) == 0)
        return CopyString(model.c_str());
    return CopyString((manufacturer + " " + model).c_str());
}

// mainRenderer.JGetInternalPath: Context.getFilesDir(); here %APPDATA%\com.NamcoNetworks.MsPacMan\files, made on first use
char *JavaCallback_GetInternalPath()
{
    static std::string path;
    if (path.empty()) {
#ifdef _WIN32
        path = PackageFolder() + "\\files";
#else
        path = PackageFolder() + "/files";
#endif
        MakeFolders(path);
    }
    return CopyString(path.c_str());
}

// mainRenderer.JCreateFolder: makes path/name and any missing parents; false when it already exists
int JavaCallback_CreateFolder(const char *path, const char *name)
{
    std::string folder = std::string(path) + "/" + name;
    struct stat info;
    if (stat(folder.c_str(), &info) == 0)
        return 0;
    return MakeFolders(folder) ? 1 : 0;
}

// empty in libfmk.so
void JavaCallback_DeleteFolders()
{
}

// mainRenderer.JSetCanRotate only logged
void JavaCallback_CanRotate(bool canRotate)
{
    _nwKrnOutPrintfI("!!!!!!!!!!!!!!!!!!!JSetCanRotate     %s\n", canRotate ? "true" : "false");
}

// mainRenderer.JGetOrientation: 0 portrait, 1 reverse portrait, 2 landscape, 3 reverse landscape. A PC screen is landscape.
int JavaCallback_GetOrientation()
{
    return 2;
}

// mainRenderer.JGoToMarketGamePage: market://details?id=<package>
void JavaCallback_GoToMarketGamePage()
{
    char *package = GetAppPackageName();
    OpenUrl(std::string("market://details?id=") + package);
    free(package);
}

// JPopInstallQuestion is not in the .apk's Java code
void JavaCallback_PopInstallQuestion()
{
}

// mainRenderer.LaunchLink
void JavaCallback_Launch_Link(const char *url)
{
    OpenUrl(url);
}

// mainRenderer.DoEmailLaunch: a new mail to the address with the subject
void JavaCallback_DoEmailLaunch(const char *address, const char *subject)
{
    std::string url = std::string("mailto:") + address + "?subject=";
    for (const char *c = subject; *c != '\0'; c++) {
        unsigned char byte = (unsigned char)*c;
        if (isalnum(byte) || byte == '-' || byte == '_' || byte == '.' || byte == '~') {
            url += (char)byte;
        } else {
            char escaped[4];
            snprintf(escaped, sizeof(escaped), "%%%02X", byte);
            url += escaped;
        }
    }
#ifdef _WIN32
    ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
#else
    _nwKrnOutPrintfI("open %s\n", url.c_str());
#endif
}

// mainRenderer.PromptRateMe: the message with three buttons (rate now, later, never); the title was not used.
// Rating now also opened the game's store page.
void JavaCallback_PromptRateMe(const char *message, const char *, const char *rateNow, const char *later, const char *never)
{
    int answer = 1;
#ifdef _WIN32
    std::string text = std::string(message) + "\n\nYes: " + rateNow + "\nNo: " + later + "\nCancel: " + never;
    int pressed = MessageBoxA(nullptr, text.c_str(), "Ms. PAC-MAN", MB_YESNOCANCEL);
    answer = pressed == IDYES ? 0 : (pressed == IDNO ? 1 : 2);
#else
    (void)message;
    (void)rateNow;
    (void)later;
    (void)never;
#endif
    if (g_pfnRateAppAnswer != nullptr)
        g_pfnRateAppAnswer(answer);
    if (answer == 0)
        JavaCallback_GoToMarketGamePage();
}

// mainRenderer.JSetVibrate used the phone's vibrator; a PC has none
void JavaCallback_SetVibrate(int)
{
}

// mainRenderer.getNetworkCurrentStatus always answered false
bool JavaCallback_getNetworkCurrentStatus()
{
    return false;
}

// empty in libfmk.so
char *JavaCallback_GetDownloadPath()
{
    return nullptr;
}

void JavaCallback_GetDeviceId()
{
}

void JavaCallback_DoPhoneCall()
{
}

int JavaCallback_CanDoPhoneCall()
{
    return 0;
}

// JInitMsaLib is not in the .apk's Java code
void JavaCallback_InitMsaLib(const char *, const char *, const char *)
{
}

// ---------------------------------------------------------------- game controllers

// NwControllerManager.isControllerConnected: only controller 3, the HID one
bool JavaCallback_isControllerConnected(int controller)
{
    if (controller == 3)
        return g_bHidControllerConnected;
    return false;
}

bool JavaCallback_isAnyControllerConnected()
{
    return JavaCallback_isControllerConnected(3);
}

// NwControllerManager.forceSendControllerStateChanged: re-announces controller 3 to the engine; the window layer
// does that when it sees the controller
void JavaCallback_forceSendControllerStateChanged()
{
}

// ---------------------------------------------------------------- audio

void JavaCallback_SetNbOfSounds(int)
{
}

bool JavaCallback_LoadAudio(const char *)
{
    return true;
}

void JavaCallback_ReleaseAudio(const char *)
{
}

void JavaCallback_AudioPlay(const char *, bool)
{
}

void JavaCallback_AudioStop(const char *)
{
}

void JavaCallback_AudioPause(const char *)
{
}

void JavaCallback_AudioResume(const char *)
{
}

// already empty in libfmk.so
int JavaCallback_AudioIsPlaying()
{
    return 0;
}

void JavaCallback_AudioSetAndApplyVolume(const char *, int, bool)
{
}

void JavaCallback_SetAudioPosition(const char *, long long)
{
}

// ---------------------------------------------------------------- saved settings of older versions

// Android kept each SharedPreferences file at <app folder>/shared_prefs/<name>.xml
static std::string PreferencesFile(const char *file)
{
    return PackageFolder() + "/shared_prefs/" + file + ".xml";
}

static std::string Unescape(const std::string &text)
{
    std::string result;
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == '&') {
            size_t end = text.find(';', i);
            std::string entity = end == std::string::npos ? "" : text.substr(i + 1, end - i - 1);
            if (entity == "amp") result += '&';
            else if (entity == "lt") result += '<';
            else if (entity == "gt") result += '>';
            else if (entity == "quot") result += '"';
            else if (entity == "apos") result += '\'';
            else { result += '&'; continue; }
            i = end;
        } else {
            result += text[i];
        }
    }
    return result;
}

// Finds <type name="key" ...> in an Android preferences file; gives the value attribute, or the text up to </type>
static bool ReadPreference(const char *file, const char *type, const char *key, std::string &value)
{
    FILE *in = fopen(PreferencesFile(file).c_str(), "rb");
    if (in == nullptr)
        return false;
    std::string xml;
    char buffer[4096];
    size_t got;
    while ((got = fread(buffer, 1, sizeof(buffer), in)) > 0)
        xml.append(buffer, got);
    fclose(in);
    std::string open = std::string("<") + type + " name=\"" + key + "\"";
    size_t at = xml.find(open);
    if (at == std::string::npos)
        return false;
    size_t close = xml.find('>', at);
    if (close == std::string::npos)
        return false;
    std::string tag = xml.substr(at, close - at);
    size_t attribute = tag.find("value=\"");
    if (attribute != std::string::npos) {
        size_t start = attribute + 7;
        value = Unescape(tag.substr(start, tag.find('"', start) - start));
        return true;
    }
    std::string ending = std::string("</") + type + ">";
    size_t end = xml.find(ending, close);
    if (end == std::string::npos)
        return false;
    value = Unescape(xml.substr(close + 1, end - close - 1));
    return true;
}

// PreferenceManager.SharedPreferences_Exists
bool JavaCallback_SharedPreferences_Exists(const char *file)
{
    struct stat info;
    if (stat(PreferencesFile(file).c_str(), &info) != 0) {
        _nwKrnOutPrintfI("NamcoWorks::PreferenceManager: SharedPreferences does not exist\n");
        return false;
    }
    _nwKrnOutPrintfI("NamcoWorks::PreferenceManager: SharedPreferences %s : exists\n", file);
    return true;
}

// PreferenceManager.SharedPreferences_GetBool: the default passed in is ignored, a missing key reads false
bool JavaCallback_SharedPreferences_GetBool(const char *file, const char *key, const bool *)
{
    std::string value;
    if (!ReadPreference(file, "boolean", key, value))
        return false;
    return value == "true";
}

int JavaCallback_SharedPreferences_GetInt(const char *file, const char *key, const int *defaultValue)
{
    std::string value;
    if (!ReadPreference(file, "int", key, value))
        return *defaultValue;
    return atoi(value.c_str());
}

char *JavaCallback_SharedPreferences_GetString(const char *file, const char *key, const char *defaultValue)
{
    std::string value;
    if (!ReadPreference(file, "string", key, value))
        return CopyString(defaultValue);
    return CopyString(value.c_str());
}

// ---------------------------------------------------------------- Facebook and Twitter (no Java classes)

void JavaCallback_Facebook_App_Init(const char *, const char *, const char *, const char *)
{
}

void JavaCallback_Facebook_Login()
{
}

void JavaCallback_Facebook_Logout()
{
}

bool JavaCallback_Facebook_IsLoggedIn()
{
    return false;
}

char *JavaCallback_Facebook_GetFirstName()
{
    return nullptr;
}

char *JavaCallback_Facebook_GetLastName()
{
    return nullptr;
}

void JavaCallback_Facebook_Set_Action_Link(const char *, const char *)
{
}

void JavaCallback_Facebook_Post(const char *, const char *, const char *, const char *)
{
}

void JavaCallback_Facebook_Send_Request(const char *, bool)
{
}

void JavaCallback_Facebook_GetFriendsListRequest()
{
}

void JavaCallback_Twitter_App_Init(const char *, const char *)
{
}

void JavaCallback_Tweet(const char *)
{
}

void JavaCallback_GetFriendsList()
{
}

// ---------------------------------------------------------------- already empty in libfmk.so

void JavaCallback_Flurry_Init() {}
void JavaCallback_Flurry_LogEvent() {}
void JavaCallback_Flurry_LogEventTimed() {}
void JavaCallback_Flurry_EndEventTimed() {}
void JavaCallback_Flurry_LogEventWithParameters() {}
void JavaCallback_Flurry_EndEventTimedWithParameters() {}
void JavaCallback_OpenFeint_Init() {}
void JavaCallback_OpenFeint_LaunchDashboard() {}
void JavaCallback_OpenFeint_PostAchievementProgress() {}
void JavaCallback_AnchorsNamcoBar() {}
void JavaCallback_SetAdvertVisible() {}
int JavaCallback_GetAdBarHeight() { return 0; }
void JavaCallback_initNLT() {}
void JavaCallback_initNAB() {}
void JavaCallback_initNAW() {}
void JavaCallback_initNPN() {}
int JavaCallback_DidResumeFromNAW() { return 1; }
void JavaCallback_AlertWindowStart() {}
void JavaCallback_AlertWindowCancelRequest() {}
int JavaCallback_LiveTuningBusy() { return 0; }
void JavaCallback_LiveTuningSetDownloadLocation() {}
int JavaCallback_LiveTuningCheckSDCardState() { return 0; }
void JavaCallback_LiveTuningMoveToInternalMemory() {}
void JavaCallback_LiveTuningStart() {}
long long JavaCallback_LiveTuningGetTotalSize() { return 0; }
void JavaCallback_LiveTuningStartDownload() {}
void JavaCallback_LiveTuningStopDownload() {}
char *JavaCallback_LiveTuningFolder() { return nullptr; }

// ---------------------------------------------------------------- in-app purchases

// main.InitIAPManager is not in the .apk's Java code
void JavaCallback_InitNwIAPManager()
{
}

void JavaCallback_InitIAPManager()
{
    _nwKrnOutPrintfI("JavaCallback_InitIAPManager@ call ignored.");
}

void JavaCallback_RequestProduct()
{
    _nwKrnOutPrintfI("JavaCallback_RequestProduct@ call ignored");
}

void JavaCallback_CheckProductsState()
{
    _nwKrnOutPrintfI("JavaCallback_CheckProductsState@ call ignored");
}

void JavaCallback_GetPricingInfo()
{
    _nwKrnOutPrintfI("JavaCallback_GetPricingInfo@ call ignored");
}

char *JavaCallback_GetOrderID()
{
    _nwKrnOutPrintfI("JavaCallback_GetOrderID@ call ignored");
    return nullptr;
}

char *JavaCallback_GetMarketCurrency()
{
    _nwKrnOutPrintfI("JavaCallback_GetMarketCurrency@ call ignored");
    return nullptr;
}
