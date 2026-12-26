// The functions libfmk.so gave its Java side to start and run the game with (outside any namespace). The window calls
// them in place of the Java code.
#pragma once

void appInit(int width, int height);            // after initApkManager, with the renderer's context current
void appInitRenderer(int width, int height);    // the window has a new size
void RunMain();                                 // one frame; it does not return once the game has shut down
void appTouch(float x, float y, short index, int action);   // action: 0 down, 1 up, 2 move

void LoadModulesAndProcesses();
void StartModulesAndProcesses();
void UnloadModulesAndProcesses();
