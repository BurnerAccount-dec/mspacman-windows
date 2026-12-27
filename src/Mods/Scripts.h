// New, not in the game: scripts in Lua 5.4 that are told what happens in a game and can change it. A script has functions with fixed
// names, on_dot and so on, and calls those of the table "game" (GameLibrary.h). Each has a state of its own and only Lua's harmless
// libraries: of the disk it sees only its own folders in mods, and it cannot start programs. docs/MODDING.md describes the functions.
#pragma once
#include "Game/CMaze.h"
#include <map>
#include <string>
#include <vector>

struct lua_State;

class Scripts
{
public:
    struct Script
    {
        std::string m_sName;
        lua_State *m_pState;
        size_t m_nMemory;
        bool m_bWorks;                              // not after a mistake
        std::map<std::string, std::string> m_Data;  // what it keeps, with the kind of value as the first letter
        bool m_bDataChanged;
    };

    enum { DRAW_NOTHING, DRAW_MAZE, DRAW_OVER };    // m_eDrawing

    static void Clear();
    static void Add(const std::string &name, const std::string &text);      // and runs it
    static Script *GetScript(lua_State *state);
    static void SendMessage(lua_State *state);      // all its arguments, to the other scripts

    // what happens. A script can give other points for what is eaten; these return what counts.
    static void OnStage(int stage);
    static void OnStageCleared(int stage);
    static void OnLife(int lives);
    static void OnPlay();
    static int OnDot(int index, unsigned char tile, int points);
    static int OnFruitEaten(int points);
    static void OnFruitBurst(CMaze::Point tile);
    static int OnMonsterCaught(int monster, int points);
    static void OnExtraLife(int lives);
    static void OnLifeLost(int lives);
    static void OnGameOver(int score);
    static void OnGameWon(int score);
    static void OnPause(bool paused);
    static void OnFrame(int ticks);     // of a game that is going on: what the monsters and the fruit do now, and the time
    static void OnDraw(bool over);
    static int ChooseWay(int monster, CMaze::Point from, int direction, CMaze::Point &target);     // -1 for the usual one
    static unsigned int OnDirection(unsigned int key);      // what it means, or 0
    static bool OnTouch(float x, float y, const char *kind);        // whether a script wants it for itself
    static bool OnKey(int key, bool pressed);               // the same; the keys are Windows' virtual keys
    static void ForgetKeys();
    static bool IsKeyDown(int key);
    static int FindKey(const char *name);                   // -1 for none

    static const char *GetMonsterState(int monster);
    static int m_nCaughtPoints;         // for the last monster, to be shown
    static int m_nNextStage;            // from 1, when a script chose it; else 0
    static int m_eDrawing;

private:
    static bool StartCall(Script &script, const char *function);
    static bool Call(Script &script, int arguments, int results);
    static bool TakeAnswer(Script &script);         // whether it is true
    static int TakePoints(Script &script, int points);
    static void OnNothing(const char *function);
    static void OnNumber(const char *function, int number);
    static void OnFruit(const char *function);
    static void Fail(Script &script);
    static bool IsPlaying();                        // the page of the game is seen
    static void ReadData(Script &script);
    static void WriteData(Script &script);
    static void *Allocate(void *script, void *memory, size_t oldSize, size_t newSize);

    static std::vector<Script *> m_Scripts;
    static const char *m_szMonsterStates[4];    // as they were in the last frame; null for not known
    static bool m_bFruitShown;                  // the same
    static bool m_bPower;
    static bool m_bKeys[256];
    static int m_nMessages;                     // how many are on their way
    static int m_nDataTime;                     // since what is kept was written
};
