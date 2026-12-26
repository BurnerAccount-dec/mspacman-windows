// POSIX names the Android build used, mapped to the Visual C++ runtime.
#pragma once
#ifdef _MSC_VER
#include <string.h>
#define strcasecmp _stricmp
#define strncasecmp _strnicmp
#else
#include <strings.h>
#endif
