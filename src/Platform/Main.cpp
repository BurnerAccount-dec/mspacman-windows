// The Windows program: a window with an OpenGL context, in place of the Android build's main, mainGLSurfaceView and
// mainRenderer classes.
//
//   mspacman.exe ["Ms. Pac-Man.apk"] [width height] [--write-mazes]
//
// When the .apk is not given it is looked for next to the program, in the current folder, where it was the last time and in the
// Downloads folder; after that the player is asked for it. A folder "mods" next to the program changes the game (Mods/ModFolder.h);
// --write-mazes puts the game's own mazes into it, as a start for new ones.
#include "Game/App.h"
#include "Game/PacManTEWindow.h"
#include "Mods/ModFolder.h"
#include "Mods/Scripts.h"
#include "NamcoWorks/Grin/InputEvents.h"
#include "NamcoWorks/System/Configuration/DeviceProfile.h"
#include "NamcoWorks/System/Kernel/Root.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorksApi/Streams/ApkManager.h"
#include "Platform/GLES11.h"
#include "Platform/JavaBridge.h"
#include <cstdlib>
#include <cstring>
#include <string>
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <shlobj.h>

using NamcoWorks::System::Configuration::DeviceProfile;
using NamcoWorks::System::Kernel::Root;

static const char APK_NAME[] = "Ms. Pac-Man.apk";
static const char WINDOW_TITLE[] = "Ms. PAC-MAN";
static const char WINDOW_TITLE_MODS[] = "Ms. PAC-MAN (with mods)";

// the size the window opens at, when the screen has room for it: the game is for screens held upright
static const int DEFAULT_WIDTH = 600;
static const int DEFAULT_HEIGHT = 1024;

static bool s_bGameRunning;     // appInit has been called

static void ShowError(const char *message)
{
    MessageBoxA(nullptr, message, WINDOW_TITLE, MB_OK | MB_ICONERROR);
}

// ---------------------------------------------------------------- input

// 0x400 and the virtual key, as mainGLSurfaceView sent them; Escape is the device's back button
static void SendKey(WPARAM key, bool pressed)
{
    switch (key) {
    case VK_ESCAPE:
    case VK_BACK:
        SendKeyFromVirtualKeyboard(0x400 + VK_BACK, 0, pressed);
        break;
    case VK_RETURN:
    case VK_UP:
    case VK_DOWN:
    case VK_LEFT:
    case VK_RIGHT:
        SendKeyFromVirtualKeyboard(0x400 + (int)key, 0, pressed);
        break;
    }
}

// the mouse is the first finger
static void SendTouch(LPARAM position, int action)
{
    appTouch((float)GET_X_LPARAM(position), (float)GET_Y_LPARAM(position), 0, action);
}

static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (!s_bGameRunning)
        return DefWindowProcA(window, message, wParam, lParam);
    switch (message) {
    case WM_CLOSE:
        PacManTEWindow::StopThreadAndDestroy();     // the last RunMain ends the program
        return 0;
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED) {
            Root::Suspend();
        } else {
            Root::Resume();
            int width = LOWORD(lParam);
            int height = HIWORD(lParam);
            if (width != DeviceProfile::m_nScreenWidth || height != DeviceProfile::m_nScreenHeight)
                appInitRenderer(width, height);
        }
        return 0;
    case WM_LBUTTONDOWN:
        SetCapture(window);
        SendTouch(lParam, 0);
        return 0;
    case WM_MOUSEMOVE:
        if ((wParam & MK_LBUTTON) != 0 && GetCapture() == window)
            SendTouch(lParam, 2);
        return 0;
    case WM_LBUTTONUP:
        if (GetCapture() == window) {
            ReleaseCapture();
            SendTouch(lParam, 1);
        }
        return 0;
    case WM_KEYDOWN:
        if ((lParam & (1 << 30)) == 0 && !Scripts::OnKey((int)wParam, true))      // not a repeat
            SendKey(wParam, true);
        return 0;
    case WM_KEYUP:
        if (!Scripts::OnKey((int)wParam, false))
            SendKey(wParam, false);
        return 0;
    case WM_KILLFOCUS:
        Scripts::ForgetKeys();
        return 0;
    case WM_ERASEBKGND:
        return 1;
    }
    return DefWindowProcA(window, message, wParam, lParam);
}

// ---------------------------------------------------------------- window and OpenGL

static HWND MakeWindow(int width, int height)
{
    const DWORD style = WS_OVERLAPPEDWINDOW;
    WNDCLASSA windowClass = {};
    windowClass.style = CS_OWNDC;
    windowClass.lpfnWndProc = WindowProc;
    windowClass.hInstance = GetModuleHandleA(nullptr);
    windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
    windowClass.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    windowClass.lpszClassName = "MsPacMan";
    RegisterClassA(&windowClass);

    RECT screen;
    SystemParametersInfoA(SPI_GETWORKAREA, 0, &screen, 0);
    RECT border = { 0, 0, 0, 0 };
    AdjustWindowRect(&border, style, FALSE);
    int room = (screen.bottom - screen.top) - (border.bottom - border.top);
    if (width <= 0 || height <= 0) {
        height = room < DEFAULT_HEIGHT ? room : DEFAULT_HEIGHT;
        width = height * DEFAULT_WIDTH / DEFAULT_HEIGHT;
    }
    int outerWidth = width + (border.right - border.left);
    int outerHeight = height + (border.bottom - border.top);
    int x = screen.left + ((screen.right - screen.left) - outerWidth) / 2;
    int y = screen.top + ((screen.bottom - screen.top) - outerHeight) / 2;
    return CreateWindowExA(0, windowClass.lpszClassName, WINDOW_TITLE, style, x, y < screen.top ? screen.top : y,
                           outerWidth, outerHeight, nullptr, nullptr, windowClass.hInstance, nullptr);
}

static HGLRC MakeContext(HDC device)
{
    PIXELFORMATDESCRIPTOR format = {};
    format.nSize = sizeof(format);
    format.nVersion = 1;
    format.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    format.iPixelType = PFD_TYPE_RGBA;
    format.cColorBits = 24;
    format.cAlphaBits = 8;
    format.cDepthBits = 24;
    format.cStencilBits = 8;
    int index = ChoosePixelFormat(device, &format);
    if (index == 0 || !SetPixelFormat(device, index, &format))
        return nullptr;
    HGLRC context = wglCreateContext(device);
    if (context != nullptr && !wglMakeCurrent(device, context)) {
        wglDeleteContext(context);
        context = nullptr;
    }
    return context;
}

// newer functions come from the driver, those of OpenGL 1.1 from opengl32.dll
static void *GetGLFunction(const char *name)
{
    PROC function = wglGetProcAddress(name);
    INT_PTR value = (INT_PTR)function;
    if (-1 <= value && value <= 3)      // the failures of different drivers
        function = (PROC)GetProcAddress(GetModuleHandleA("opengl32.dll"), name);
    return (void *)function;
}

// ---------------------------------------------------------------- start-up

static bool FileExists(const std::string &path)
{
    DWORD attributes = GetFileAttributesA(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

static const char SETTINGS_KEY[] = "Software\\MsPacMan";
static const char APK_VALUE[] = "Apk";

// the file the player chose, or "" when there was none
static std::string GetLastApk()
{
    char path[MAX_PATH] = "";
    DWORD size = sizeof(path);
    HKEY key;
    if (RegOpenKeyExA(HKEY_CURRENT_USER, SETTINGS_KEY, 0, KEY_READ, &key) != ERROR_SUCCESS)
        return "";
    DWORD type = 0;
    LSTATUS result = RegQueryValueExA(key, APK_VALUE, nullptr, &type, (BYTE *)path, &size);
    RegCloseKey(key);
    path[MAX_PATH - 1] = '\0';
    return result == ERROR_SUCCESS && type == REG_SZ ? path : "";
}

static void SetLastApk(const std::string &path)
{
    HKEY key;
    if (RegCreateKeyExA(HKEY_CURRENT_USER, SETTINGS_KEY, 0, nullptr, 0, KEY_WRITE, nullptr, &key, nullptr) != ERROR_SUCCESS)
        return;
    RegSetValueExA(key, APK_VALUE, 0, REG_SZ, (const BYTE *)path.c_str(), (DWORD)path.size() + 1);
    RegCloseKey(key);
}

static std::string GetDownloadsFolder()
{
    std::string folder;
    PWSTR wide = nullptr;
    char path[MAX_PATH] = "";
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Downloads, 0, nullptr, &wide)) &&
        WideCharToMultiByte(CP_ACP, 0, wide, -1, path, MAX_PATH, nullptr, nullptr) != 0)
        folder = path;
    CoTaskMemFree(wide);
    return folder;
}

// "" when the player does not choose one
static std::string AskForApk()
{
    char path[MAX_PATH] = "";
    std::string folder = GetDownloadsFolder();
    OPENFILENAMEA dialog = {};
    dialog.lStructSize = sizeof(dialog);
    dialog.lpstrFilter = "Ms. PAC-MAN for Android (*.apk)\0*.apk\0";
    dialog.lpstrFile = path;
    dialog.nMaxFile = MAX_PATH;
    dialog.lpstrInitialDir = folder.c_str();
    dialog.lpstrTitle = "Where is your Ms. Pac-Man.apk?";
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameA(&dialog))
        return "";
    SetLastApk(path);
    return path;
}

// with a separator at its end
static std::string GetProgramFolder()
{
    char program[MAX_PATH];
    GetModuleFileNameA(nullptr, program, MAX_PATH);
    std::string path(program);
    return path.substr(0, path.find_last_of('\\') + 1);
}

static std::string FindApk()
{
    const std::string places[] = { GetProgramFolder() + APK_NAME, APK_NAME, GetLastApk(),
                                   GetDownloadsFolder() + "\\" + APK_NAME };
    for (const std::string &place : places) {
        if (FileExists(place))
            return place;
    }
    return AskForApk();
}

// mainRenderer.onDrawFrame's choice, from the user's Windows language: the texts there are, or English
static void SetLanguage()
{
    char language[16] = "";
    char country[16] = "";
    GetLocaleInfoA(LOCALE_USER_DEFAULT, LOCALE_SISO639LANGNAME, language, sizeof(language));
    GetLocaleInfoA(LOCALE_USER_DEFAULT, LOCALE_SISO3166CTRYNAME, country, sizeof(country));
    static const char *const texts[][2] = { { "fr", "FR" }, { "it", "IT" }, { "de", "DE" }, { "ja", "JP" }, { "es", "ES" }, { "ca", "ES" } };
    const char *code = "EN";
    for (const char *const *text : texts) {
        if (_stricmp(language, text[0]) == 0)
            code = text[1];
    }
    if (_stricmp(language, "pt") == 0 && _stricmp(country, "BR") == 0)
        code = "PT-BR";
    DeviceProfile::SetLanguageCode(code);
    DeviceProfile::SetCountryCode(country);
}

int main(int argc, char **argv)
{
    bool writeMazes = 1 < argc && strcmp(argv[argc - 1], "--write-mazes") == 0;
    argc = writeMazes ? argc - 1 : argc;
    std::string apk = 1 < argc ? argv[1] : FindApk();
    if (apk.empty())
        return 0;       // not chosen
    if (!FileExists(apk)) {
        ShowError(("There is no file \"" + apk + "\".").c_str());
        return 1;
    }

    SetProcessDPIAware();
    HWND window = 3 < argc ? MakeWindow(atoi(argv[2]), atoi(argv[3])) : MakeWindow(0, 0);
    HDC device = window != nullptr ? GetDC(window) : nullptr;
    if (device == nullptr || MakeContext(device) == nullptr || !GLES11::Load(GetGLFunction)) {
        ShowError("OpenGL could not be started. Check that the graphics driver is installed.");
        return 1;
    }

    NamcoWorks::System::Reflection::RegisterClasses();      // done as the library was loaded, in the game
    SetLanguage();
    std::string mods = GetProgramFolder() + "mods";
    if (ModFolder::Open(mods))
        SetWindowTextA(window, WINDOW_TITLE_MODS);
    initApkManager(apk.c_str());
    RECT client;
    GetClientRect(window, &client);
    ShowWindow(window, SW_SHOW);
    appInit(client.right, client.bottom);
    s_bGameRunning = true;
    if (writeMazes) {
        if (ModFolder::WriteOriginals(mods))
            MessageBoxA(window, ("The game's own mazes and stages are in " + mods + "\\originals now.").c_str(), WINDOW_TITLE, MB_OK);
        else
            ShowError(("The files could not be written to " + mods + "\\originals.").c_str());
    }

    while (true) {
        MSG message;
        while (PeekMessageA(&message, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&message);
            DispatchMessageA(&message);
        }
        if (g_bExitRequested) {
            g_bExitRequested = false;
            PacManTEWindow::StopThreadAndDestroy();
        }
        if (Root::IsKernelSuspended()) {
            Sleep(20);      // minimized: nothing is drawn
            RunMain();
            continue;
        }
        GLES11::glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        GLES11::glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        RunMain();
        SwapBuffers(device);
        std::string errors = ModFolder::TakeErrors();
        if (!errors.empty())
            MessageBoxA(window, errors.c_str(), WINDOW_TITLE_MODS, MB_OK | MB_ICONWARNING);
    }
}
