// The engine's log output. On Android _nwKrnOutPrintfI went to logcat (tag "NamcoWorks"); here it goes to stdout and, in a debugger, to its output window.
#pragma once
void _nwKrnOutPrintfI(const char *format, ...);
