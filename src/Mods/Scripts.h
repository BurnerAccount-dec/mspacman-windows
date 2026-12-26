// New, not in the game: scripts in Lua 5.4 that are told what happens in a game and can change it. A script has functions with fixed
// names, on_dot and so on, and calls those of the table "game". Each has a state of its own and only Lua's harmless libraries: it cannot
// open files or start programs. docs/MODDING.md describes the functions.
#pragma once
#include <string>
#include <vector>

struct lua_State;

class Scripts
{
public:
    static void Clear();
    static void Add(const std::string &name, const std::string &text);      // and runs it

    // what happens. A script can give other points for what is eaten; these return what counts.
    static void OnStage(int stage);
    static void OnStageCleared(int stage);
    static int OnDot(int index, unsigned char tile, int points);
    static int OnFruitEaten(int points);
    static int OnMonsterCaught(int monster, int points);
    static void OnLifeLost(int lives);
    static void OnGameOver(int score);
    static void OnFrame(int ticks);     // of a game that is going on: what the monsters and the fruit do now, and the time

    static int m_nCaughtPoints;         // for the last monster, to be shown

private:
    struct Script
    {
        std::string m_sName;
        lua_State *m_pState;
        size_t m_nMemory;
        bool m_bWorks;                  // not after a mistake
    };

    static bool StartCall(Script &script, const char *function);
    static bool Call(Script &script, int arguments, int results);
    static int TakePoints(Script &script, int points);
    static void OnNumber(const char *function, int number);
    static void OnFruit(const char *function);
    static void Fail(Script &script);
    static void *Allocate(void *script, void *memory, size_t oldSize, size_t newSize);
    static const char *GetMonsterState(int monster);

    static std::vector<Script *> m_Scripts;
    static const char *m_szMonsterStates[4];    // as they were in the last frame; null for not known
    static bool m_bFruitShown;                  // the same

    friend struct GameLibrary;
};
