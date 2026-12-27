// A stand-in OpenGL driver for the checks (see GLRecorder.cpp)
#pragma once
#include <string>

// One operation per line, e.g. "start", "blend 3 0", "tex 0 1"; returns the log of the GL calls
std::string RunGLScenario(const char *text);
// adds a "LOG format" line (for a test build that catches the engine's log output)
void GLRecorderLog(const char *format);
// for long checks that do not look at the calls
void GLRecorderForget();
