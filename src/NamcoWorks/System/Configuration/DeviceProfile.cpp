#include "NamcoWorks/System/Configuration/DeviceProfile.h"
#include "NamcoWorksApi/Split.h"

namespace NamcoWorks { namespace System { namespace Configuration {

using NamcoWorksApi::Types::Array;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::nwRectT;

int DeviceProfile::m_nDPI = 120;
int DeviceProfile::m_nFontScaling = 100;
bool DeviceProfile::m_bIsRetina;
String DeviceProfile::m_timeZone;
String DeviceProfile::m_countryCode;
String DeviceProfile::m_languageCode;
bool DeviceProfile::m_bIsTablet;
Array<String> DeviceProfile::m_pProgramArgs;
void *DeviceProfile::m_iSurfaceHandle;
int DeviceProfile::m_nOrientation;
int DeviceProfile::m_nScreenWidth;
int DeviceProfile::m_nScreenHeight;

// 0x2f74b8
bool DeviceProfile::HasKeyboard()
{
    return false;
}

// 0x2f74c0
int DeviceProfile::GetRenderableType()
{
    return 1;
}

// 0x2f74cc: leaves the rectangle as it is
void DeviceProfile::TransformCoordinates(nwRectT<int> &)
{
}

// 0x2f74d0
void DeviceProfile::SetDPI(int dpi)
{
    m_nDPI = dpi;
}

// 0x2f74e0
int DeviceProfile::GetDPI()
{
    return m_nDPI;
}

// 0x2f7f2c
String &DeviceProfile::GetLanguageCode()
{
    return m_languageCode;
}

// 0x2f7f38
String &DeviceProfile::GetCountryCode()
{
    return m_countryCode;
}

// 0x332bf4
void DeviceProfile::SetLanguageCode(const char *code)
{
    if (code != nullptr)
        m_languageCode = String(code);
}

// 0x332ca0
void DeviceProfile::SetCountryCode(const char *code)
{
    if (code != nullptr)
        m_countryCode = String(code);
}

// 0x2f7f44: a tablet when the longer side is over 6.5 inches
void DeviceProfile::DetectTabletOrPhone(int width, int height)
{
    float longer = width > height ? (float)width : (float)height;
    m_bIsTablet = longer / (float)GetDPI() > 6.5f;
}

// 0x3294d0
String DeviceProfile::GetModel()
{
    return String("Android Device");
}

// 0x329500
String DeviceProfile::GetOsVersion()
{
    return String("TODO: android");
}

// 0x37e598: split at spaces, added to the arguments already there
void DeviceProfile::SetProgramArgs(const String &arguments)
{
    NamcoWorksApi::Split(arguments, " ", m_pProgramArgs);
}

// 0x3a07b4
void DeviceProfile::SetProgramArgs(int count, char **arguments)
{
    m_pProgramArgs.Resize(0);
    for (int i = 0; i < count; i++)
        m_pProgramArgs.Add(String(arguments[i]));
}

} } }
