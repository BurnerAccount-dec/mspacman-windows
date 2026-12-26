#include "Platform/Log.h"
#include <cstdarg>
#include <cstdio>
#include <cstring>
#ifdef _WIN32
#include <windows.h>
#endif

void _nwKrnOutPrintfI(const char *format, ...)
{
    char buffer[2048];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    // each call was one logcat entry, so each is one line here
    size_t length = strlen(buffer);
    if (length == 0 || buffer[length - 1] != '\n') {
        if (length + 1 < sizeof(buffer)) {
            buffer[length] = '\n';
            buffer[length + 1] = 0;
        } else {
            buffer[sizeof(buffer) - 2] = '\n';
        }
    }
    fputs(buffer, stdout);
    fflush(stdout);
#ifdef _WIN32
    OutputDebugStringA(buffer);
#endif
}
