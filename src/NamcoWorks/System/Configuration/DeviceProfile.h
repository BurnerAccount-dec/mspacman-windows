// NamcoWorks::System::Configuration::DeviceProfile (libfmk.so, arm64): the device's static settings.
#pragma once
#include "NamcoWorksApi/Types/String.h"
#include "NamcoWorksApi/Types/Array.h"
#include "NamcoWorksApi/Types/Rect.h"

namespace NamcoWorks { namespace System { namespace Configuration {

class DeviceProfile
{
public:
    static int m_nDPI;              // 0x5ba188: 120 until the Java side sets it
    static int m_nFontScaling;      // 0x5ba18c: 100
    static bool m_bIsRetina;        // 0x5bda90
    static NamcoWorksApi::Types::String m_timeZone;      // 0x5bda98
    static NamcoWorksApi::Types::String m_countryCode;   // 0x5bdac8
    static NamcoWorksApi::Types::String m_languageCode;  // 0x5bdaf8
    static bool m_bIsTablet;        // 0x5bdb28
    static NamcoWorksApi::Types::Array<NamcoWorksApi::Types::String> m_pProgramArgs;  // 0x5bdb30: argument 0 is the program
    static void *m_iSurfaceHandle;  // 0x5bdb60
    static int m_nOrientation;      // 0x5bdb68
    static int m_nScreenWidth;      // 0x5bdb6c
    static int m_nScreenHeight;     // 0x5bdb70

    static bool HasKeyboard();
    static int GetRenderableType();
    static void TransformCoordinates(NamcoWorksApi::Types::nwRectT<int> &rect);
    static void SetDPI(int dpi);
    static int GetDPI();
    static NamcoWorksApi::Types::String &GetLanguageCode();
    static NamcoWorksApi::Types::String &GetCountryCode();
    static void SetLanguageCode(const char *code);
    static void SetCountryCode(const char *code);
    static void DetectTabletOrPhone(int width, int height);
    static NamcoWorksApi::Types::String GetModel();
    static NamcoWorksApi::Types::String GetOsVersion();
    static void SetProgramArgs(const NamcoWorksApi::Types::String &arguments);
    static void SetProgramArgs(int count, char **arguments);
};

} } }
