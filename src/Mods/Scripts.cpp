// New, not in the game: see Scripts.h.
#include "Mods/Scripts.h"
#include "Game/CBridge.h"
#include "Game/CFruitAI.h"
#include "Game/CGameLoop.h"
#include "Game/CProgressData.h"
#include "Game/Camera.h"
#include "Game/GamePage.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "Mods/Effects.h"
#include "Mods/GameLibrary.h"
#include "Mods/ModFolder.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>
extern "C" {
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
}

using GameLibrary::DIRECTIONS;
using GameLibrary::GetCellName;
using GameLibrary::GetColumn;
using GameLibrary::GetFruitName;
using GameLibrary::GetRow;
using GameLibrary::MONSTERS;

int Scripts::m_nCaughtPoints;
int Scripts::m_nNextStage;
int Scripts::m_eDrawing;
std::vector<Scripts::Script *> Scripts::m_Scripts;
const char *Scripts::m_szMonsterStates[4];
bool Scripts::m_bFruitShown;
bool Scripts::m_bPower;
bool Scripts::m_bKeys[256];
int Scripts::m_nMessages;
int Scripts::m_nDataTime;

enum {
    MOST_INSTRUCTIONS = 20000000,       // in one call; a script that never ends is stopped
    MOST_MEMORY = 64 << 20,             // of one script
    MOST_POINTS = 1000000
};

static CGameSettings &GetSettings()
{
    return CBridge::GetInstance()->m_Settings;
}

// ---------------------------------------------------------------- the scripts

void *Scripts::Allocate(void *data, void *memory, size_t oldSize, size_t newSize)
{
    Script *script = (Script *)data;
    if (memory == nullptr)
        oldSize = 0;        // it is a kind of object then
    if (newSize == 0) {
        free(memory);
        script->m_nMemory -= oldSize;
        return nullptr;
    }
    if (oldSize < newSize && MOST_MEMORY < script->m_nMemory + newSize - oldSize)
        return nullptr;
    void *moved = realloc(memory, newSize);
    if (moved != nullptr)
        script->m_nMemory += newSize - oldSize;
    return moved;
}

// from then on after every instruction, so that the script cannot catch it and go on
static void StopLongCall(lua_State *state, lua_Debug *)
{
    lua_sethook(state, StopLongCall, LUA_MASKCOUNT, 1);
    luaL_error(state, "it takes too long; is there a loop without an end?");
}

static int AddTraceback(lua_State *state)
{
    const char *message = lua_tostring(state, 1);
    luaL_traceback(state, state, message != nullptr ? message : "an error without a text", 1);
    return 1;
}

static int OpenLibraries(lua_State *state)
{
    static const luaL_Reg libraries[] = {
        { LUA_GNAME, luaopen_base }, { LUA_TABLIBNAME, luaopen_table }, { LUA_STRLIBNAME, luaopen_string },
        { LUA_MATHLIBNAME, luaopen_math }, { LUA_UTF8LIBNAME, luaopen_utf8 }, { LUA_COLIBNAME, luaopen_coroutine },
    };
    static const char *const notForScripts[] = { "dofile", "loadfile", "load", "collectgarbage" };
    for (const luaL_Reg &library : libraries) {
        luaL_requiref(state, library.name, library.func, 1);
        lua_pop(state, 1);
    }
    for (const char *name : notForScripts) {
        lua_pushnil(state);
        lua_setglobal(state, name);
    }
    GameLibrary::Open(state);
    return 0;
}

void Scripts::Clear()
{
    for (Script *script : m_Scripts) {
        WriteData(*script);
        if (script->m_pState != nullptr)
            lua_close(script->m_pState);
        delete script;
    }
    m_Scripts.clear();
    for (const char *&state : m_szMonsterStates)
        state = nullptr;
    m_bFruitShown = false;
    m_bPower = false;
    m_nCaughtPoints = 0;
    m_nNextStage = 0;
    GameLibrary::Forget();
    Effects::Reset();
}

void Scripts::Add(const std::string &name, const std::string &text)
{
    Script *script = new Script{ name, nullptr, 0, true, {}, false };
    ReadData(*script);
    m_Scripts.push_back(script);
    script->m_pState = lua_newstate(Allocate, script);
    if (script->m_pState == nullptr) {
        script->m_bWorks = false;
        return;
    }
    *(Script **)lua_getextraspace(script->m_pState) = script;
    lua_pushcfunction(script->m_pState, OpenLibraries);
    if (!Call(*script, 0, 0))
        return;
    if (luaL_loadbufferx(script->m_pState, text.data(), text.size(), ("=" + name).c_str(), "t") != LUA_OK) {
        Fail(*script);
        return;
    }
    if (Call(*script, 0, 0))
        ModFolder::Log(name + " is running.");
}

// it is not called again; the text at the top of the stack is taken away
void Scripts::Fail(Script &script)
{
    const char *text = lua_tostring(script.m_pState, -1);
    ModFolder::ReportError(std::string(text != nullptr ? text : "an error without a text") + "\n" + script.m_sName + " is not used any more in this game.");
    script.m_bWorks = false;
    Effects::Reset();       // it might be the one that made them
    lua_pop(script.m_pState, 1);
}

// whether it has this function, which is on the stack then
bool Scripts::StartCall(Script &script, const char *function)
{
    if (!script.m_bWorks || !lua_checkstack(script.m_pState, 20))
        return false;
    lua_pushglobaltable(script.m_pState);
    lua_pushstring(script.m_pState, function);
    lua_rawget(script.m_pState, -2);
    lua_remove(script.m_pState, -2);
    if (lua_isfunction(script.m_pState, -1))
        return true;
    lua_pop(script.m_pState, 1);
    return false;
}

bool Scripts::Call(Script &script, int arguments, int results)
{
    lua_sethook(script.m_pState, StopLongCall, LUA_MASKCOUNT, MOST_INSTRUCTIONS);
    // below the function. What a script does can lead to the next call of it, before the first one is over.
    int handler = lua_gettop(script.m_pState) - arguments;
    lua_pushcfunction(script.m_pState, AddTraceback);
    lua_insert(script.m_pState, handler);
    bool works = lua_pcall(script.m_pState, arguments, results, handler) == LUA_OK;
    lua_remove(script.m_pState, handler);
    if (!works)
        Fail(script);
    return works;
}

// the points that a function returned, if it did
int Scripts::TakePoints(Script &script, int points)
{
    if (lua_isnumber(script.m_pState, -1)) {
        lua_Number value = lua_tonumber(script.m_pState, -1);
        points = 0.0 < value ? (int)std::min(value, (lua_Number)MOST_POINTS) : 0;
    }
    lua_pop(script.m_pState, 1);
    return points;
}

// ---------------------------------------------------------------- what happens

void Scripts::OnNothing(const char *function)
{
    if (!ModFolder::IsInUse())
        return;
    for (Script *script : m_Scripts) {
        if (StartCall(*script, function))
            Call(*script, 0, 0);
    }
}

void Scripts::OnNumber(const char *function, int number)
{
    if (!ModFolder::IsInUse())
        return;
    for (Script *script : m_Scripts) {
        if (!StartCall(*script, function))
            continue;
        lua_pushinteger(script->m_pState, number);
        Call(*script, 1, 0);
    }
}

void Scripts::OnStage(int stage)
{
    for (const char *&state : m_szMonsterStates)
        state = nullptr;
    OnNumber("on_stage", stage + 1);
}

void Scripts::OnStageCleared(int stage)
{
    OnNumber("on_stage_cleared", stage + 1);
}

void Scripts::OnLife(int lives)
{
    m_bPower = false;
    OnNumber("on_life", lives);
}

void Scripts::OnPlay()
{
    OnNothing("on_play");
}

void Scripts::OnExtraLife(int lives)
{
    OnNumber("on_extra_life", lives);
}

void Scripts::OnGameWon(int score)
{
    OnNumber("on_game_won", score);
}

void Scripts::OnPause(bool paused)
{
    OnNothing(paused ? "on_pause" : "on_resume");
}

void Scripts::OnLifeLost(int lives)
{
    OnNumber("on_life_lost", lives);
}

void Scripts::OnGameOver(int score)
{
    OnNumber("on_game_over", score);
    Effects::Reset();
}

int Scripts::OnDot(int index, unsigned char tile, int points)
{
    if (!ModFolder::IsInUse())
        return points;
    CMaze::Point place = CMaze::VRAM2TilePos(index);
    for (Script *script : m_Scripts) {
        if (!StartCall(*script, "on_dot"))
            continue;
        lua_pushinteger(script->m_pState, GetColumn(place.x));
        lua_pushinteger(script->m_pState, GetRow(place.y));
        lua_pushstring(script->m_pState, GetCellName(tile));
        lua_pushinteger(script->m_pState, points);
        if (Call(*script, 4, 1))
            points = TakePoints(*script, points);
    }
    return points;
}

int Scripts::OnFruitEaten(int points)
{
    m_bFruitShown = false;
    if (!ModFolder::IsInUse())
        return points;
    for (Script *script : m_Scripts) {
        if (!StartCall(*script, "on_fruit_eaten"))
            continue;
        lua_pushstring(script->m_pState, GetFruitName(GetSettings().m_nFruit));
        lua_pushinteger(script->m_pState, points);
        if (Call(*script, 2, 1))
            points = TakePoints(*script, points);
    }
    return points;
}

int Scripts::OnMonsterCaught(int monster, int points)
{
    if (ModFolder::IsInUse()) {
        for (Script *script : m_Scripts) {
            if (!StartCall(*script, "on_monster_caught"))
                continue;
            lua_pushstring(script->m_pState, MONSTERS[monster]);
            lua_pushinteger(script->m_pState, points);
            if (Call(*script, 2, 1))
                points = TakePoints(*script, points);
        }
    }
    m_nCaughtPoints = points;
    return points;
}

void Scripts::OnFruit(const char *function)
{
    for (Script *script : m_Scripts) {
        if (!StartCall(*script, function))
            continue;
        lua_pushstring(script->m_pState, GetFruitName(GetSettings().m_nFruit));
        lua_pushinteger(script->m_pState, GetSettings().m_nFruitScore);
        Call(*script, 2, 0);
    }
}

// a bonus item and a power pellet are gone
void Scripts::OnFruitBurst(CMaze::Point tile)
{
    m_bFruitShown = false;      // that is not on_fruit_left
    if (!ModFolder::IsInUse())
        return;
    for (Script *script : m_Scripts) {
        if (!StartCall(*script, "on_fruit_burst"))
            continue;
        lua_pushstring(script->m_pState, GetFruitName(GetSettings().m_nFruit));
        lua_pushinteger(script->m_pState, GetColumn(tile.x));
        lua_pushinteger(script->m_pState, GetRow(tile.y));
        Call(*script, 3, 0);
    }
}

const char *Scripts::GetMonsterState(int number)
{
    const CGameSettings &settings = GetSettings();
    const CGhostAI &monster = settings.m_pGhosts[number];
    if (monster.m_eDead != CGhostAI::DEAD_NOT)
        return "eyes";
    if (monster.m_bPanic)
        return "frightened";
    if (monster.m_eHome == CGhostAI::HOME_WAITS || monster.m_eHome == CGhostAI::HOME_TO_MIDDLE)
        return "nest";
    if (monster.m_eHome == CGhostAI::HOME_THROUGH_DOOR)
        return "leaving";
    bool rests = CProgressData::GetInstance()->GetStage(settings.m_nLevel).m_bRestMode && settings.m_nChange % 2 == 0 &&
                 !(number == CGhostAI::BLINKY && settings.m_bFewPellets);
    return rests ? "resting" : "chasing";
}

void Scripts::OnFrame(int ticks)
{
    if (!ModFolder::IsInUse() || m_Scripts.empty())
        return;
    const CGameSettings &settings = GetSettings();
    for (int i = 0; i < CGhostAI::COUNT; i++) {
        const char *state = settings.m_pGhosts[i].CanGetUpdate() ? GetMonsterState(i) : nullptr;
        const char *before = m_szMonsterStates[i];
        m_szMonsterStates[i] = state;
        if (state == nullptr || before == nullptr || strcmp(state, before) == 0)
            continue;
        for (Script *script : m_Scripts) {
            if (!StartCall(*script, "on_monster"))
                continue;
            lua_pushstring(script->m_pState, MONSTERS[i]);
            lua_pushstring(script->m_pState, state);
            lua_pushstring(script->m_pState, before);
            Call(*script, 3, 0);
        }
    }
    if (settings.m_bFruitShown != m_bFruitShown) {
        m_bFruitShown = settings.m_bFruitShown;
        OnFruit(m_bFruitShown ? "on_fruit" : "on_fruit_left");
    }
    if (settings.m_Puckman.m_bPower != m_bPower) {
        m_bPower = settings.m_Puckman.m_bPower;
        OnNothing(m_bPower ? "on_power" : "on_power_end");
    }
    for (Script *script : m_Scripts) {
        if (!StartCall(*script, "on_tick"))
            continue;
        lua_pushinteger(script->m_pState, ticks);
        lua_pushinteger(script->m_pState, Effects::m_nRealTime);
        Call(*script, 2, 0);
    }
    enum { DATA_TIME = 2000 };
    m_nDataTime = m_nDataTime + Effects::m_nRealTime;
    if (m_nDataTime < DATA_TIME)
        return;
    m_nDataTime = 0;
    for (Script *script : m_Scripts)
        WriteData(*script);
}

// over the maze, before its picture is bent, and then over everything
void Scripts::OnDraw(bool over)
{
    if (!ModFolder::IsInUse() || m_Scripts.empty())
        return;
    int state = GetSettings().m_nState;
    if (state == CGameLoop::STATE_NEW_GAME || state == CGameLoop::STATE_NEXT_STAGE)
        return;         // the next maze is there already, but on_stage has not told them of it yet
    m_eDrawing = over ? DRAW_OVER : DRAW_MAZE;
    OnNothing(over ? "on_draw_over" : "on_draw");
    m_eDrawing = DRAW_NOTHING;
}

// A script can return the direction it goes on in from this cell, or a place for it to go to
int Scripts::ChooseWay(int monster, CMaze::Point from, int direction, CMaze::Point &target)
{
    if (!ModFolder::IsInUse())
        return -1;
    int chosen = -1;
    for (Script *script : m_Scripts) {
        if (!StartCall(*script, "on_monster_way"))
            continue;
        lua_State *state = script->m_pState;
        lua_pushstring(state, MONSTERS[monster]);
        lua_pushinteger(state, GetColumn(from.x));
        lua_pushinteger(state, GetRow(from.y));
        lua_pushstring(state, DIRECTIONS[direction]);
        lua_pushinteger(state, GetColumn(target.x));
        lua_pushinteger(state, GetRow(target.y));
        if (!Call(*script, 6, 2))
            continue;
        if (lua_type(state, -2) == LUA_TSTRING) {
            for (int way = 0; way < 4; way++) {
                CMaze::Point step = CMaze::GetStep(way);
                bool open = !CBridge::GetInstance()->m_pGameLoop->m_Maze.IsThisTileAWall(from.x + step.x, from.y + step.y);
                if (open && strcmp(lua_tostring(state, -2), DIRECTIONS[way]) == 0)
                    chosen = way;
            }
        } else if (lua_isnumber(state, -2) && lua_isnumber(state, -1)) {
            auto limit = [](lua_Number value) { return (int)std::max(-200.0, std::min(200.0, value)); };
            target = { CMaze::GetMapColumns() - 2 - limit(lua_tonumber(state, -2)), limit(lua_tonumber(state, -1)) + 1 };
        }
        lua_pop(state, 2);
    }
    return chosen;
}

// ---------------------------------------------------------------- keys and touches

bool Scripts::IsPlaying()
{
    if (m_Scripts.empty() || !ModFolder::IsInUse())
        return false;
    PacManTEAPP *game = PacManTEWindow::GetInstance()->GetGameInstance();
    return game != nullptr && game->m_pCurrentPage != nullptr && game->m_pCurrentPage->IsKindOf(GamePage::CD);
}

bool Scripts::TakeAnswer(Script &script)
{
    bool answer = lua_toboolean(script.m_pState, -1) != 0;
    lua_pop(script.m_pState, 1);
    return answer;
}

// she is told to go somewhere, by a key or a swipe. A script can return another direction, or false for none.
unsigned int Scripts::OnDirection(unsigned int key)
{
    if (!ModFolder::IsInUse())
        return key;
    for (Script *script : m_Scripts) {
        int direction = -1;
        for (int i = 0; i < 4; i++) {
            if (key == (unsigned int)CBridge::DIRECTION_KEYS[i])
                direction = i;
        }
        if (direction == -1 || !StartCall(*script, "on_direction"))
            continue;
        lua_State *state = script->m_pState;
        lua_pushstring(state, DIRECTIONS[direction]);
        if (!Call(*script, 1, 1))
            continue;
        if (lua_isboolean(state, -1) && !lua_toboolean(state, -1))
            key = 0;
        for (int i = 0; i < 4 && lua_type(state, -1) == LUA_TSTRING; i++) {
            if (strcmp(lua_tostring(state, -1), DIRECTIONS[i]) == 0)
                key = (unsigned int)CBridge::DIRECTION_KEYS[i];
        }
        lua_pop(state, 1);
    }
    return key;
}

bool Scripts::OnTouch(float x, float y, const char *kind)
{
    if (!IsPlaying())
        return false;
    const CBridge *bridge = CBridge::GetInstance();
    int cameraX, cameraY;
    Camera::GetOffset(cameraX, cameraY);
    float size = (float)bridge->m_nTileSize;
    bool taken = false;
    for (Script *script : m_Scripts) {
        if (!StartCall(*script, "on_touch"))
            continue;
        lua_pushnumber(script->m_pState, (lua_Number)((x - (float)(bridge->m_nMazeX - cameraX)) / size + 0.5f));
        lua_pushnumber(script->m_pState, (lua_Number)((y - (float)(bridge->m_nMazeY - cameraY)) / size + 0.5f));
        lua_pushstring(script->m_pState, kind);
        if (Call(*script, 3, 1))
            taken = TakeAnswer(*script) || taken;
    }
    return taken;
}

// letters and digits have their own names
static const struct { int key; const char *name; } KEYS[] = {
    { 0x08, "backspace" }, { 0x09, "tab" }, { 0x0d, "enter" }, { 0x10, "shift" }, { 0x11, "ctrl" }, { 0x1b, "escape" }, { 0x20, "space" },
    { 0x21, "page_up" }, { 0x22, "page_down" }, { 0x23, "end" }, { 0x24, "home" }, { 0x25, "left" }, { 0x26, "up" }, { 0x27, "right" },
    { 0x28, "down" }, { 0x2d, "insert" }, { 0x2e, "delete" }, { 0x70, "f1" }, { 0x71, "f2" }, { 0x72, "f3" }, { 0x73, "f4" }, { 0x74, "f5" },
    { 0x75, "f6" }, { 0x76, "f7" }, { 0x77, "f8" }, { 0x78, "f9" }, { 0x7a, "f11" }, { 0x7b, "f12" },
};

int Scripts::FindKey(const char *name)
{
    if (name[0] != 0 && name[1] == 0) {
        if ('a' <= name[0] && name[0] <= 'z')
            return name[0] - 'a' + 'A';
        if ('0' <= name[0] && name[0] <= '9')
            return name[0];
    }
    for (const auto &key : KEYS) {
        if (strcmp(key.name, name) == 0)
            return key.key;
    }
    return -1;
}

bool Scripts::IsKeyDown(int key)
{
    return m_bKeys[key & 0xff];
}

void Scripts::ForgetKeys()
{
    for (bool &key : m_bKeys)
        key = false;
}

// Escape always does what it does, so that every game can be left
bool Scripts::OnKey(int key, bool pressed)
{
    enum { ESCAPE = 0x1b };
    if (key < 0 || 0xff < key)
        return false;
    m_bKeys[key] = pressed;
    if (!IsPlaying())
        return false;
    char letter[2] = { (char)('A' <= key && key <= 'Z' ? key - 'A' + 'a' : key), 0 };
    const char *name = ('A' <= key && key <= 'Z') || ('0' <= key && key <= '9') ? letter : nullptr;
    for (const auto &item : KEYS) {
        if (item.key == key)
            name = item.name;
    }
    bool taken = false;
    for (Script *script : m_Scripts) {
        if (name == nullptr || !StartCall(*script, "on_key"))
            continue;
        lua_pushstring(script->m_pState, name);
        lua_pushboolean(script->m_pState, pressed);
        if (Call(*script, 2, 1))
            taken = TakeAnswer(*script) || taken;
    }
    return taken && key != ESCAPE;
}

// ---------------------------------------------------------------- messages, and what is kept

Scripts::Script *Scripts::GetScript(lua_State *state)
{
    return *(Script **)lua_getextraspace(state);
}

void Scripts::SendMessage(lua_State *state)
{
    enum { MOST_MESSAGES = 10 };        // scripts that answer each other without an end
    if (MOST_MESSAGES <= m_nMessages) {
        luaL_error(state, "too many messages are on their way");
        return;
    }
    const Script *sender = GetScript(state);
    m_nMessages++;
    for (Script *script : m_Scripts) {
        if (script == sender || !StartCall(*script, "on_message"))
            continue;
        lua_pushstring(script->m_pState, sender->m_sName.c_str());
        int count = lua_gettop(state);
        for (int i = 1; i <= count; i++) {
            switch (lua_type(state, i)) {
            case LUA_TBOOLEAN: lua_pushboolean(script->m_pState, lua_toboolean(state, i)); break;
            case LUA_TNUMBER: lua_pushnumber(script->m_pState, lua_tonumber(state, i)); break;
            case LUA_TSTRING: lua_pushstring(script->m_pState, lua_tostring(state, i)); break;
            default: lua_pushnil(script->m_pState); break;
            }
        }
        Call(*script, count + 1, 0);
    }
    m_nMessages--;
}

// a line for each: its name, a tab, and its value after a letter for what it is; tabs, new lines and backslashes are written as in Lua
void Scripts::ReadData(Script &script)
{
    std::string text;
    if (!ModFolder::ReadOwnFile("data", script.m_sName + ".txt", text))
        return;
    std::string parts[2];
    int part = 0;
    for (size_t i = 0; i < text.size(); i++) {
        char c = text[i];
        if (c == '\t' && part == 0) {
            part = 1;
        } else if (c == '\n') {
            if (!parts[0].empty() && !parts[1].empty())
                script.m_Data[parts[0]] = parts[1];
            parts[0].clear();
            parts[1].clear();
            part = 0;
        } else if (c == '\\' && i + 1 < text.size()) {
            i++;
            parts[part] += text[i] == 'n' ? '\n' : text[i] == 't' ? '\t' : text[i] == 'r' ? '\r' : text[i];
        } else if (c != '\r') {
            parts[part] += c;
        }
    }
}

void Scripts::WriteData(Script &script)
{
    if (!script.m_bDataChanged)
        return;
    script.m_bDataChanged = false;
    auto write = [](const std::string &value) {
        std::string line;
        for (char c : value)
            line += c == '\n' ? "\\n" : c == '\t' ? "\\t" : c == '\r' ? "\\r" : c == '\\' ? "\\\\" : std::string(1, c);
        return line;
    };
    std::string text;
    for (const auto &item : script.m_Data)
        text += write(item.first) + "\t" + write(item.second) + "\n";
    ModFolder::WriteData(script.m_sName, text);
}
