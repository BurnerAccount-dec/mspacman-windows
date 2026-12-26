// New, not in the game: see Scripts.h.
#include "Mods/Scripts.h"
#include "Game/CBridge.h"
#include "Game/CFruitAI.h"
#include "Game/CGameLoop.h"
#include "Game/CProgressData.h"
#include "Game/PacManTEWindow.h"
#include "Game/SoundLoader.h"
#include "Mods/Effects.h"
#include "Mods/ModFolder.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>
extern "C" {
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
}

int Scripts::m_nCaughtPoints;
std::vector<Scripts::Script *> Scripts::m_Scripts;
const char *Scripts::m_szMonsterStates[4];
bool Scripts::m_bFruitShown;

enum {
    MOST_INSTRUCTIONS = 20000000,       // in one call; a script that never ends is stopped
    MOST_MEMORY = 64 << 20,             // of one script
    MOST_POINTS = 1000000
};

// by CStageData's DIRECTION_ and CGhostAI's numbers
static const char *const DIRECTIONS[] = { "right", "down", "left", "up", nullptr };
static const char *const MONSTERS[] = { "blinky", "pinky", "inky", "clyde", nullptr };

static const struct { const char *name, *picture; } FRUITS[] = {
    { "cherries", "ID1_CHERRIES" }, { "strawberry", "ID2_STRAWBERRY" }, { "peach", "ID3_PEACH" }, { "apple", "ID4_APPLE" },
    { "pretzel", "ID6_PRETZEL" }, { "pear", "ID7_PEAR" }, { "banana", "ID8_BANANA" },
};

static const struct { const char *name; int tile; } CELLS[] = {
    { "wall", CProgressData::TILE_WALL }, { "road", CProgressData::TILE_ROAD }, { "dot", CProgressData::TILE_PELLET },
    { "power", CProgressData::TILE_POWER_PELLET }, { "fat", CProgressData::TILE_FAT_PELLET }, { "fast", CProgressData::TILE_FAST_PELLET },
};

static const struct { const char *name; int sound; } SOUNDS[] = {
    { "extra_life", SoundLoader::SOUND_EXTRA_LIFE }, { "fruit", SoundLoader::SOUND_FRUIT }, { "fruit_bounce", SoundLoader::SOUND_FRUIT_BOUNCE },
    { "monster", SoundLoader::SOUND_EAT_GHOST }, { "bonus", SoundLoader::SOUND_BONUS_SCORE }, { "dot", SoundLoader::SOUND_PELLET_FRUIT },
};

static CGameSettings &GetSettings()
{
    return CBridge::GetInstance()->m_Settings;
}

static CMaze &GetMaze()
{
    return CBridge::GetInstance()->m_pGameLoop->m_Maze;
}

// A place in a script is a column and a row, from 1, as in a maze's file; the game's map is turned.
static int GetColumn(int tileX)
{
    return 30 - tileX;
}

static int GetRow(int tileY)
{
    return tileY - 1;
}

static const char *GetCellName(int tile)
{
    for (const auto &cell : CELLS) {
        if (cell.tile == tile)
            return cell.name;
    }
    return "road";
}

static const char *GetFruitName(int fruit)
{
    for (const auto &item : FRUITS) {
        if (atoi(item.picture + 2) - 1 == fruit)
            return item.name;
    }
    return "other";
}

// ---------------------------------------------------------------- the table "game". No object with a destructor is alive where a function
// can end with an error: Lua leaves it with a jump.

struct GameLibrary
{
    static int Score(lua_State *state)
    {
        lua_pushinteger(state, GetSettings().m_nScore);
        return 1;
    }

    static int AddScore(lua_State *state)
    {
        lua_Integer points = std::min<lua_Integer>(luaL_checkinteger(state, 1), MOST_POINTS);
        CGameSettings &settings = GetSettings();
        GetMaze().UpdateScore((int)std::max<lua_Integer>(points, -settings.m_nScore));
        return 0;
    }

    static int Lives(lua_State *state)
    {
        lua_pushinteger(state, GetSettings().m_nLives);
        return 1;
    }

    static int SetLives(lua_State *state)
    {
        lua_Integer lives = luaL_checkinteger(state, 1);
        luaL_argcheck(state, 0 <= lives && lives <= 99, 1, "it has to be from 0 to 99");
        GetSettings().m_nLives = (int)lives;
        return 0;
    }

    static int Stage(lua_State *state)
    {
        lua_pushinteger(state, GetSettings().m_nLevel + 1);
        return 1;
    }

    static int DotsLeft(lua_State *state)
    {
        lua_pushinteger(state, GetSettings().m_nPellets - GetSettings().m_nPelletsEaten);
        return 1;
    }

    // the map's index of the place in the first two arguments
    static int CheckPlace(lua_State *state)
    {
        lua_Integer column = luaL_checkinteger(state, 1);
        lua_Integer row = luaL_checkinteger(state, 2);
        luaL_argcheck(state, 1 <= column && column <= 28, 1, "the columns are from 1 to 28");
        luaL_argcheck(state, 1 <= row && row <= 31, 2, "the rows are from 1 to 31");
        CMaze::Point tile = CMaze::EditorTile2GameTile((int)column - 1, (int)row - 1);
        return CMaze::TilePos2VRAM(tile.x, tile.y);
    }

    static int GetCell(lua_State *state)
    {
        lua_pushstring(state, GetCellName(GetSettings().m_Vram[CheckPlace(state)]));
        return 1;
    }

    // what lies on a road. Walls stay as they are. False where there is one.
    static int SetCell(lua_State *state)
    {
        int index = CheckPlace(state);
        const char *name = luaL_checkstring(state, 3);
        int tile = -1;
        for (const auto &cell : CELLS) {
            if (cell.tile != CProgressData::TILE_WALL && strcmp(cell.name, name) == 0)
                tile = cell.tile;
        }
        luaL_argcheck(state, tile != -1, 3, "it has to be \"road\", \"dot\", \"power\", \"fat\" or \"fast\"");
        CGameSettings &settings = GetSettings();
        bool road = settings.m_Vram[index] != CProgressData::TILE_WALL;
        if (road) {
            int before = CProgressData::IsPellet(settings.m_Vram[index]) ? 1 : 0;
            settings.m_nPellets = settings.m_nPellets + (CProgressData::IsPellet((unsigned char)tile) ? 1 : 0) - before;
            settings.m_Vram[index] = settings.m_PlayerPellets[index] = (unsigned char)tile;
        }
        lua_pushboolean(state, road);
        return 1;
    }

    static void PushCharacter(lua_State *state, int tileX, int tileY, int direction)
    {
        lua_createtable(state, 0, 4);
        lua_pushinteger(state, GetColumn(tileX));
        lua_setfield(state, -2, "x");
        lua_pushinteger(state, GetRow(tileY));
        lua_setfield(state, -2, "y");
        lua_pushstring(state, DIRECTIONS[direction & 3]);
        lua_setfield(state, -2, "direction");
    }

    static int Player(lua_State *state)
    {
        const CPuckmanAI &player = GetSettings().m_Puckman;
        PushCharacter(state, player.m_nTileX, player.m_nTileY, player.m_nDirection);
        return 1;
    }

    // nil for one that this maze does not have
    static int Monster(lua_State *state)
    {
        int number = luaL_checkoption(state, 1, nullptr, MONSTERS);
        CGhostAI &monster = GetSettings().m_pGhosts[number];
        if (!monster.CanGetUpdate()) {
            lua_pushnil(state);
            return 1;
        }
        PushCharacter(state, monster.m_Tile.x, monster.m_Tile.y, monster.m_nDirection);
        lua_pushstring(state, Scripts::GetMonsterState(number));
        lua_setfield(state, -2, "state");
        return 1;
    }

    // it turns round at the next cell
    static int TurnMonster(lua_State *state)
    {
        GetSettings().m_pGhosts[luaL_checkoption(state, 1, nullptr, MONSTERS)].m_bTurnRound = true;
        return 0;
    }

    // out of the nest, if it still waits there
    static int ReleaseMonster(lua_State *state)
    {
        int number = luaL_checkoption(state, 1, nullptr, MONSTERS);
        CGhostAI &monster = GetSettings().m_pGhosts[number];
        bool waits = monster.CanGetUpdate() && monster.m_eDead == CGhostAI::DEAD_NOT && monster.m_eHome == CGhostAI::HOME_WAITS;
        if (waits)
            monster.m_eHome = number == CGhostAI::INKY || number == CGhostAI::CLYDE ? CGhostAI::HOME_TO_MIDDLE : CGhostAI::HOME_THROUGH_DOOR;
        lua_pushboolean(state, waits);
        return 1;
    }

    // as a power pellet does; for so many seconds, or as long as in this stage
    static int Frighten(lua_State *state)
    {
        CGameSettings &settings = GetSettings();
        lua_Number seconds = luaL_optnumber(state, 1, -1.0);
        luaL_argcheck(state, seconds <= 60.0, 1, "it can be at most 60 seconds");
        int stageSteps = settings.m_nPowerSteps;
        if (0.0 <= seconds) {
            double stepTime = (double)CProgressData::GetInstance()->m_nStepTime * 1.25 / 16.0;      // CMaze::Run's, in milliseconds
            settings.m_nPowerSteps = (int)(seconds * 1000.0 / stepTime);
        }
        GetMaze().StartPower();
        settings.m_nPowerSteps = stageSteps;
        return 0;
    }

    static int Calm(lua_State *)
    {
        if (GetSettings().m_Puckman.m_bPower)
            GetSettings().m_nPowerLeft = 1;     // it ends with the next step
        return 0;
    }

    // Any of the stage's fruits, or this one. False when there is one already, or no tunnel it could come from.
    static int ShowFruit(lua_State *state)
    {
        const char *name = luaL_optstring(state, 1, nullptr);
        lua_Integer points = luaL_optinteger(state, 2, -1);
        const char *picture = nullptr;
        for (const auto &fruit : FRUITS) {
            if (name != nullptr && strcmp(fruit.name, name) == 0)
                picture = fruit.picture;
        }
        luaL_argcheck(state, name == nullptr || picture != nullptr, 1, "there is no such fruit");
        luaL_argcheck(state, points <= MOST_POINTS, 2, "it is too much");
        CGameSettings &settings = GetSettings();
        bool shown = settings.m_pFruit->Appear();
        if (shown && picture != nullptr) {
            settings.m_nFruit = atoi(picture + 2) - 1;
            settings.m_nFruitFrame = PacManTEWindow::GetInstance()->GetPooledSprite(ResourcesPool::SPRITE_FRUITS)->GetFrameByName(picture);
        }
        if (shown && 0 <= points)
            settings.m_nFruitScore = (int)points;
        lua_pushboolean(state, shown);
        return 1;
    }

    static int HideFruit(lua_State *)
    {
        if (GetSettings().m_bFruitShown)
            GetSettings().m_pFruit->Remove();
        return 0;
    }

    // nil when there is none
    static int Fruit(lua_State *state)
    {
        const CGameSettings &settings = GetSettings();
        if (!settings.m_bFruitShown) {
            lua_pushnil(state);
            return 1;
        }
        PushCharacter(state, settings.m_pFruit->m_Tile.x, settings.m_pFruit->m_Tile.y, settings.m_pFruit->m_nDirection);
        lua_pushstring(state, GetFruitName(settings.m_nFruit));
        lua_setfield(state, -2, "name");
        lua_pushinteger(state, settings.m_nFruitScore);
        lua_setfield(state, -2, "points");
        return 1;
    }

    static int PlaySound(lua_State *state)
    {
        const char *name = luaL_checkstring(state, 1);
        for (const auto &sound : SOUNDS) {
            if (strcmp(sound.name, name) == 0) {
                SoundLoader::GetInstance()->PlaySound(sound.sound);
                return 0;
            }
        }
        return luaL_argerror(state, 1, "there is no such sound");
    }

    // a number of the table in the first argument, within these limits; the usual one when it is not there
    static float TakeNumber(lua_State *state, const char *name, float usual, float least, float most)
    {
        lua_getfield(state, 1, name);
        float value = lua_isnumber(state, -1) ? (float)lua_tonumber(state, -1) : usual;
        lua_pop(state, 1);
        return least <= value && value <= most ? value : value < least ? least : value > most ? most : usual;
    }

    // all of the view; what is not in the table is as usual again
    static int SetView(lua_State *state)
    {
        luaL_checktype(state, 1, LUA_TTABLE);
        const float most = 1000000.0f;
        Effects::View view;
        view.m_fAngle = TakeNumber(state, "angle", 0.0f, -most, most);
        view.m_fZoom = TakeNumber(state, "zoom", 1.0f, 0.1f, 4.0f);
        view.m_fWave = TakeNumber(state, "wave", 0.0f, 0.0f, 1.0f);
        view.m_fTwist = TakeNumber(state, "twist", 0.0f, -360.0f, 360.0f);
        view.m_fPhase = TakeNumber(state, "phase", 0.0f, -most, most);
        view.m_fColors = TakeNumber(state, "colors", 0.0f, 0.0f, 1.0f);
        view.m_fEcho = TakeNumber(state, "echo", 0.0f, 0.0f, 0.95f);
        view.m_fStretchX = TakeNumber(state, "stretch_x", 1.0f, -2.0f, 2.0f);
        view.m_fStretchY = TakeNumber(state, "stretch_y", 1.0f, -2.0f, 2.0f);
        view.m_nCopies = (int)TakeNumber(state, "copies", 1.0f, 1.0f, 4.0f);
        Effects::m_View = view;
        return 0;
    }

    static int SetSpeed(lua_State *state)
    {
        lua_Number speed = luaL_checknumber(state, 1);
        luaL_argcheck(state, 0.25 <= speed && speed <= 3.0, 1, "it has to be from 0.25 to 3");
        Effects::m_fSpeed = (float)speed;
        return 0;
    }

    static int SetControls(lua_State *state)
    {
        static const char *const names[] = { "normal", "turned", "reversed", nullptr };     // by Effects' CONTROLS_
        Effects::m_eControls = luaL_checkoption(state, 1, nullptr, names);
        return 0;
    }

    static int SetDisguise(lua_State *state)
    {
        static const char *const characters[] = { "blinky", "pinky", "inky", "clyde", "player", nullptr };
        int character = luaL_checkoption(state, 1, nullptr, characters);
        luaL_argcheck(state, Effects::SetDisguise(character, luaL_optstring(state, 2, nullptr)), 2, "there is no such picture");
        return 0;
    }

    static int ShowText(lua_State *state)
    {
        const char *text = luaL_checkstring(state, 1);
        lua_Number seconds = luaL_optnumber(state, 2, 2.0);
        luaL_argcheck(state, strlen(text) <= 200, 1, "it can have at most 200 characters");
        luaL_argcheck(state, 0.0 <= seconds && seconds <= 60.0, 2, "it can be at most 60 seconds");
        Effects::ShowText(text, (int)(seconds * 1000.0));
        return 0;
    }

    // to the middle of a cell. False when there is a wall, or she is caught.
    static int MovePlayer(lua_State *state)
    {
        CMaze::Point tile = CMaze::VRAM2TilePos(CheckPlace(state));
        lua_pushboolean(state, GetSettings().m_Puckman.PlaceAt(tile.x, tile.y));
        return 1;
    }

    // the same; also false when it is in the nest or only eyes
    static int MoveMonster(lua_State *state)
    {
        int number = luaL_checkoption(state, 1, nullptr, MONSTERS);
        lua_remove(state, 1);
        CMaze::Point tile = CMaze::VRAM2TilePos(CheckPlace(state));
        lua_pushboolean(state, GetSettings().m_pGhosts[number].PlaceAt(tile));
        return 1;
    }

    // print: into the log. The texts are put together in Lua's memory.
    static int Print(lua_State *state)
    {
        int count = lua_gettop(state);
        luaL_Buffer buffer;
        luaL_buffinit(state, &buffer);
        for (int i = 1; i <= count; i++) {
            if (1 < i)
                luaL_addchar(&buffer, ' ');
            luaL_tolstring(state, i, nullptr);
            luaL_addvalue(&buffer);
        }
        luaL_pushresult(&buffer);
        const char *text = lua_tostring(state, -1);
        ModFolder::Log(text);
        return 0;
    }
};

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
    static const luaL_Reg game[] = {
        { "score", GameLibrary::Score }, { "add_score", GameLibrary::AddScore }, { "lives", GameLibrary::Lives },
        { "set_lives", GameLibrary::SetLives }, { "stage", GameLibrary::Stage }, { "dots_left", GameLibrary::DotsLeft },
        { "get_cell", GameLibrary::GetCell }, { "set_cell", GameLibrary::SetCell }, { "player", GameLibrary::Player },
        { "monster", GameLibrary::Monster }, { "turn_monster", GameLibrary::TurnMonster }, { "release_monster", GameLibrary::ReleaseMonster },
        { "frighten", GameLibrary::Frighten }, { "calm", GameLibrary::Calm }, { "fruit", GameLibrary::Fruit },
        { "show_fruit", GameLibrary::ShowFruit }, { "hide_fruit", GameLibrary::HideFruit }, { "play_sound", GameLibrary::PlaySound },
        { "set_view", GameLibrary::SetView }, { "set_speed", GameLibrary::SetSpeed }, { "set_controls", GameLibrary::SetControls },
        { "set_disguise", GameLibrary::SetDisguise }, { "show_text", GameLibrary::ShowText }, { "move_player", GameLibrary::MovePlayer },
        { "move_monster", GameLibrary::MoveMonster },
        { nullptr, nullptr },
    };
    for (const luaL_Reg &library : libraries) {
        luaL_requiref(state, library.name, library.func, 1);
        lua_pop(state, 1);
    }
    for (const char *name : notForScripts) {
        lua_pushnil(state);
        lua_setglobal(state, name);
    }
    lua_register(state, "print", GameLibrary::Print);
    luaL_newlib(state, game);
    luaL_getsubtable(state, LUA_REGISTRYINDEX, LUA_LOADED_TABLE);       // where Lua finds the functions' names for its messages
    lua_pushvalue(state, -2);
    lua_setfield(state, -2, "game");
    lua_pop(state, 1);
    lua_setglobal(state, "game");
    return 0;
}

void Scripts::Clear()
{
    for (Script *script : m_Scripts) {
        if (script->m_pState != nullptr)
            lua_close(script->m_pState);
        delete script;
    }
    m_Scripts.clear();
    for (const char *&state : m_szMonsterStates)
        state = nullptr;
    m_bFruitShown = false;
    m_nCaughtPoints = 0;
    Effects::Reset();
}

void Scripts::Add(const std::string &name, const std::string &text)
{
    Script *script = new Script{ name, nullptr, 0, true };
    m_Scripts.push_back(script);
    script->m_pState = lua_newstate(Allocate, script);
    if (script->m_pState == nullptr) {
        script->m_bWorks = false;
        return;
    }
    lua_pushcfunction(script->m_pState, AddTraceback);      // stays at the bottom of the stack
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

// it is not called again; the text is at the top of the stack
void Scripts::Fail(Script &script)
{
    const char *text = lua_tostring(script.m_pState, -1);
    ModFolder::ReportError(std::string(text != nullptr ? text : "an error without a text") + "\n" + script.m_sName + " is not used any more in this game.");
    script.m_bWorks = false;
    Effects::Reset();       // it might be the one that made them
    lua_settop(script.m_pState, 1);
}

// whether it has this function, which is on the stack then
bool Scripts::StartCall(Script &script, const char *function)
{
    if (!script.m_bWorks)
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
    if (lua_pcall(script.m_pState, arguments, results, 1) == LUA_OK)
        return true;
    Fail(script);
    return false;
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
    OnNumber("on_tick", ticks);
}
