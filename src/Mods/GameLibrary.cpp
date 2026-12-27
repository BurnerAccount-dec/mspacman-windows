// New, not in the game: see GameLibrary.h. No object with a destructor is alive where a function can end with an error: Lua leaves it
// with a jump.
#include "Mods/GameLibrary.h"
#include "Game/CBridge.h"
#include "Game/CFruitAI.h"
#include "Game/CGameLoop.h"
#include "Game/CProgressData.h"
#include "Game/Camera.h"
#include "Game/GamePage.h"
#include "Game/Maze.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "Game/SoundLoader.h"
#include "Mods/Drawing.h"
#include "Mods/Effects.h"
#include "Mods/MazeFile.h"
#include "Mods/ModFolder.h"
#include "Mods/Scripts.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <map>
extern "C" {
#include "lua.h"
#include "lauxlib.h"
}

namespace GameLibrary
{

enum { MOST_POINTS = 1000000 };

const char *const DIRECTIONS[5] = { "right", "down", "left", "up", nullptr };
const char *const MONSTERS[5] = { "blinky", "pinky", "inky", "clyde", nullptr };

static const struct { const char *name, *picture; } FRUITS[] = {
    { "cherries", "ID1_CHERRIES" }, { "strawberry", "ID2_STRAWBERRY" }, { "peach", "ID3_PEACH" }, { "apple", "ID4_APPLE" },
    { "pretzel", "ID6_PRETZEL" }, { "pear", "ID7_PEAR" }, { "banana", "ID8_BANANA" },
};

static const struct { const char *name; int tile; } CELLS[] = {
    { "wall", CProgressData::TILE_WALL }, { "road", CProgressData::TILE_ROAD }, { "dot", CProgressData::TILE_PELLET },
    { "power", CProgressData::TILE_POWER_PELLET }, { "fat", CProgressData::TILE_FAT_PELLET }, { "fast", CProgressData::TILE_FAST_PELLET },
};

// all sounds of the game
static const struct { const char *name; int sound; } SOUNDS[] = {
    { "start", SoundLoader::SOUND_START }, { "die", SoundLoader::SOUND_DIE }, { "eating", SoundLoader::SOUND_EAT_CYCLE },
    { "eating_fat", SoundLoader::SOUND_EAT_FAT },
    { "siren1", SoundLoader::SOUND_SIREN }, { "siren2", SoundLoader::SOUND_SIREN + 1 }, { "siren3", SoundLoader::SOUND_SIREN + 2 },
    { "siren4", SoundLoader::SOUND_SIREN + 3 }, { "siren5", SoundLoader::SOUND_SIREN + 4 },
    { "they_meet", SoundLoader::SOUND_THEY_MEET }, { "the_chase", SoundLoader::SOUND_THE_CHASE }, { "junior", SoundLoader::SOUND_JUNIOR },
    { "monster", SoundLoader::SOUND_EAT_GHOST }, { "fruit", SoundLoader::SOUND_FRUIT }, { "eyes", SoundLoader::SOUND_EYES },
    { "power", SoundLoader::SOUND_POWER }, { "extra_life", SoundLoader::SOUND_EXTRA_LIFE }, { "eat_close", SoundLoader::SOUND_EAT_CLOSE },
    { "eat_open", SoundLoader::SOUND_EAT_OPEN }, { "fruit_bounce", SoundLoader::SOUND_FRUIT_BOUNCE },
    { "bonus", SoundLoader::SOUND_BONUS_SCORE }, { "dot", SoundLoader::SOUND_PELLET_FRUIT },
};

static std::map<std::string, int> s_OwnSounds;      // the files' names; -1 for one that cannot be played

static CGameSettings &GetSettings()
{
    return CBridge::GetInstance()->m_Settings;
}

static CMaze &GetMaze()
{
    return CBridge::GetInstance()->m_pGameLoop->m_Maze;
}

static GamePage *GetPage()
{
    return (GamePage *)PacManTEWindow::GetInstance()->GetGameInstance()->GetPageFromHistory(GamePage::CD);
}

int GetColumn(int tileX)
{
    return CMaze::GetMapColumns() - 2 - tileX;
}

int GetRow(int tileY)
{
    return tileY - 1;
}

const char *GetCellName(int tile)
{
    for (const auto &cell : CELLS) {
        if (cell.tile == tile)
            return cell.name;
    }
    return "road";
}

const char *GetFruitName(int fruit)
{
    for (const auto &item : FRUITS) {
        if (atoi(item.picture + 2) - 1 == fruit)
            return item.name;
    }
    return "other";
}

// ---------------------------------------------------------------- the first functions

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
    const CStageData *stage = CStageData::GetInstance();
    luaL_argcheck(state, 1 <= column && column <= stage->m_nColumns, 1, "the maze has no such column");
    luaL_argcheck(state, 1 <= row && row <= stage->m_nRows, 2, "the maze has no such row");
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
    for (int i = 0; i < CGhostAI::COUNT; i++) {
        CGhostAI &monster = GetSettings().m_pGhosts[i];
        monster.m_bPanic = monster.m_bPanic && (monster.m_eDead != CGhostAI::DEAD_NOT || GetSettings().m_nKiller == i + 1);
    }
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
    for (const auto &fruit : FRUITS) {
        if (atoi(fruit.picture + 2) - 1 == settings.m_nFruit) {
            lua_pushstring(state, fruit.picture);
            lua_setfield(state, -2, "picture");
        }
    }
    return 1;
}

// Where it goes next; then it goes on as before. False for a wall, or when there is none.
static int SendFruit(lua_State *state)
{
    CMaze::Point tile = CMaze::VRAM2TilePos(CheckPlace(state));
    bool possible = GetSettings().m_bFruitShown && !GetMaze().IsThisTileAWall(tile.x, tile.y);
    if (possible)
        GetSettings().m_pFruit->GoTo(tile);
    lua_pushboolean(state, possible);
    return 1;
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
    luaL_argcheck(state, 0.0 <= speed && speed <= 5.0, 1, "it has to be from 0 to 5");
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

// ---------------------------------------------------------------- values: everything the game counts, by name

enum { VALUE_NUMBER, VALUE_YES_NO, VALUE_SPEED };       // a speed is in how many of 32 steps someone moves

struct Value
{
    const char *m_szName;
    int m_eKind;
    int m_nLeast, m_nMost;          // read only when the most is less
    void *(*m_pFind)(int which);    // the monster, or the stage from 0
};

static CProgressData::Stage &GetStageData(int stage)
{
    return const_cast<CProgressData::Stage &>(CProgressData::GetInstance()->GetStage(stage));
}

static void *FindPelletScore(unsigned char tile)
{
    return const_cast<int *>(&CProgressData::GetInstance()->GetPellet(tile)->m_nScore);
}

static void *FindPelletDelay(unsigned char tile)
{
    return const_cast<int *>(&CProgressData::GetInstance()->GetPellet(tile)->m_nDelay);
}

static const Value GAME_VALUES[] = {
    { "score", VALUE_NUMBER, 0, 999999999, [](int) -> void * { return &GetSettings().m_nScore; } },
    { "lives", VALUE_NUMBER, 0, 99, [](int) -> void * { return &GetSettings().m_nLives; } },
    { "continues", VALUE_NUMBER, 0, 99, [](int) -> void * { return &CBridge::GetInstance()->m_nContinues; } },
    { "dots", VALUE_NUMBER, 0, -1, [](int) -> void * { return &GetSettings().m_nPellets; } },
    { "dots_eaten", VALUE_NUMBER, 0, -1, [](int) -> void * { return &GetSettings().m_nPelletsEaten; } },
    { "monsters", VALUE_NUMBER, 0, 4, [](int) -> void * { return &CStageData::GetInstance()->m_nGhosts; } },
    { "monsters_return", VALUE_YES_NO, 0, 1, [](int) -> void * { return &CGhostAI::m_bReturnToView; } },
    { "monsters_caught", VALUE_NUMBER, 0, 3, [](int) -> void * { return &GetSettings().m_nGhostsEaten; } },
    { "power", VALUE_YES_NO, 0, -1, [](int) -> void * { return &GetSettings().m_Puckman.m_bPower; } },
    { "power_left", VALUE_NUMBER, 1, 1000000, [](int) -> void * { return &GetSettings().m_nPowerLeft; } },
    { "power_steps", VALUE_NUMBER, 0, 1000000, [](int) -> void * { return &GetSettings().m_nPowerSteps; } },
    { "phase", VALUE_NUMBER, 0, 7, [](int) -> void * { return &GetSettings().m_nChange; } },
    { "phase_time", VALUE_NUMBER, 0, 100000000, [](int) -> void * { return &GetSettings().m_nChangeTime; } },
    { "phase_end_1", VALUE_NUMBER, 0, 2000000000, [](int) -> void * { return &GetSettings().m_nChanges[0]; } },
    { "phase_end_2", VALUE_NUMBER, 0, 2000000000, [](int) -> void * { return &GetSettings().m_nChanges[1]; } },
    { "phase_end_3", VALUE_NUMBER, 0, 2000000000, [](int) -> void * { return &GetSettings().m_nChanges[2]; } },
    { "phase_end_4", VALUE_NUMBER, 0, 2000000000, [](int) -> void * { return &GetSettings().m_nChanges[3]; } },
    { "phase_end_5", VALUE_NUMBER, 0, 2000000000, [](int) -> void * { return &GetSettings().m_nChanges[4]; } },
    { "phase_end_6", VALUE_NUMBER, 0, 2000000000, [](int) -> void * { return &GetSettings().m_nChanges[5]; } },
    { "phase_end_7", VALUE_NUMBER, 0, 2000000000, [](int) -> void * { return &GetSettings().m_nChanges[6]; } },
    { "wait_time", VALUE_NUMBER, 1, 10000000, [](int) -> void * { return &GetSettings().m_nWaitTime; } },
    { "waited", VALUE_NUMBER, 0, 10000000, [](int) -> void * { return &GetSettings().m_nWaited; } },
    { "few_dots", VALUE_YES_NO, 0, 1, [](int) -> void * { return &GetSettings().m_bFewPellets; } },
    { "fewest_dots", VALUE_YES_NO, 0, 1, [](int) -> void * { return &GetSettings().m_bFewestPellets; } },
    { "fruit_points", VALUE_NUMBER, 0, MOST_POINTS, [](int) -> void * { return &GetSettings().m_nFruitScore; } },
    { "extra_lives", VALUE_NUMBER, 0, 99, [](int) -> void * { return &GetSettings().m_nExtraLives; } },
    { "extra_life_score", VALUE_NUMBER, 0, 999999999, [](int) -> void * { return &CProgressData::GetInstance()->m_nExtraLifeScore; } },
    { "more_extra_lives", VALUE_YES_NO, 0, 1, [](int) -> void * { return &CProgressData::GetInstance()->m_bMoreExtraLives; } },
    { "step_time", VALUE_NUMBER, 32, 4096, [](int) -> void * { return &CProgressData::GetInstance()->m_nStepTime; } },
    { "siren", VALUE_NUMBER, 0, 4, [](int) -> void * { return &GetMaze().m_nSiren; } },
    { "dot_points", VALUE_NUMBER, 0, MOST_POINTS, [](int) { return FindPelletScore(CProgressData::TILE_PELLET); } },
    { "power_points", VALUE_NUMBER, 0, MOST_POINTS, [](int) { return FindPelletScore(CProgressData::TILE_POWER_PELLET); } },
    { "fat_points", VALUE_NUMBER, 0, MOST_POINTS, [](int) { return FindPelletScore(CProgressData::TILE_FAT_PELLET); } },
    { "fast_points", VALUE_NUMBER, 0, MOST_POINTS, [](int) { return FindPelletScore(CProgressData::TILE_FAST_PELLET); } },
    { "dot_delay", VALUE_NUMBER, -10000, 10000, [](int) { return FindPelletDelay(CProgressData::TILE_PELLET); } },
    { "power_delay", VALUE_NUMBER, -10000, 10000, [](int) { return FindPelletDelay(CProgressData::TILE_POWER_PELLET); } },
    { "fat_delay", VALUE_NUMBER, -10000, 10000, [](int) { return FindPelletDelay(CProgressData::TILE_FAT_PELLET); } },
    { "fast_delay", VALUE_NUMBER, -10000, 10000, [](int) { return FindPelletDelay(CProgressData::TILE_FAST_PELLET); } },
    { "caught_points_1", VALUE_NUMBER, 0, MOST_POINTS, [](int) -> void * { return &CProgressData::GetInstance()->m_GhostScores[0]; } },
    { "caught_points_2", VALUE_NUMBER, 0, MOST_POINTS, [](int) -> void * { return &CProgressData::GetInstance()->m_GhostScores[1]; } },
    { "caught_points_3", VALUE_NUMBER, 0, MOST_POINTS, [](int) -> void * { return &CProgressData::GetInstance()->m_GhostScores[2]; } },
    { "caught_points_4", VALUE_NUMBER, 0, MOST_POINTS, [](int) -> void * { return &CProgressData::GetInstance()->m_GhostScores[3]; } },
    { "arrows_fade", VALUE_YES_NO, 0, 1, [](int) -> void * { return &CGameLayoutCommon::m_bArrowsFade; } },
    { "scroll_steps", VALUE_NUMBER, 0, 64, [](int) -> void * { return &Camera::m_nSteps; } },
    { "scroll_time", VALUE_NUMBER, 0, 10000, [](int) -> void * { return &Camera::m_nTime; } },
    { "ghost_run", VALUE_NUMBER, 0, -1, [](int) -> void * { return &GetSettings().m_nGhostRun; } },
    { "fruit_run", VALUE_NUMBER, 0, -1, [](int) -> void * { return &GetSettings().m_nFruitRun; } },
    { "stage_run", VALUE_NUMBER, 0, -1, [](int) -> void * { return &GetSettings().m_nStageRun; } },
};

static const Value PLAYER_VALUES[] = {
    { "speed", VALUE_SPEED, 0, 32, [](int) -> void * { return &GetSettings().m_Puckman.m_uSpeeds[CPuckmanAI::SPEED_NORMAL]; } },
    { "speed_power", VALUE_SPEED, 0, 32, [](int) -> void * { return &GetSettings().m_Puckman.m_uSpeeds[CPuckmanAI::SPEED_POWER]; } },
    { "speed_fast", VALUE_SPEED, 0, 32, [](int) -> void * { return &GetSettings().m_Puckman.m_uSpeeds[CPuckmanAI::SPEED_FAST]; } },
    { "delay", VALUE_NUMBER, -10000, 10000, [](int) -> void * { return &GetSettings().m_Puckman.m_nDelay; } },
    { "stopped", VALUE_YES_NO, 0, -1, [](int) -> void * { return &GetSettings().m_Puckman.m_bStopped; } },
    { "dead", VALUE_YES_NO, 0, -1, [](int) -> void * { return &GetSettings().m_Puckman.m_bDead; } },
};

static const Value MONSTER_VALUES[] = {
    { "speed", VALUE_SPEED, 0, 32, [](int which) -> void * { return &GetSettings().m_pGhosts[which].m_uSpeeds[CGhostAI::SPEED_NORMAL]; } },
    { "speed_slow", VALUE_SPEED, 0, 32, [](int which) -> void * { return &GetSettings().m_pGhosts[which].m_uSpeeds[CGhostAI::SPEED_SLOW]; } },
    { "speed_fast", VALUE_SPEED, 0, 32, [](int which) -> void * { return &GetSettings().m_pGhosts[which].m_uSpeeds[CGhostAI::SPEED_FAST]; } },
    { "speed_frightened", VALUE_SPEED, 0, 32, [](int which) -> void * { return &GetSettings().m_pGhosts[which].m_uSpeeds[CGhostAI::SPEED_PANIC]; } },
    { "speed_angry", VALUE_SPEED, 0, 32, [](int which) -> void * { return &GetSettings().m_pGhosts[which].m_uSpeeds[CGhostAI::SPEED_ANGRY]; } },
    { "speed_angrier", VALUE_SPEED, 0, 32, [](int which) -> void * { return &GetSettings().m_pGhosts[which].m_uSpeeds[CGhostAI::SPEED_ANGRIER]; } },
    { "frightened", VALUE_YES_NO, 0, 1, [](int which) -> void * { return &GetSettings().m_pGhosts[which].m_bPanic; } },
    { "leaves_after", VALUE_NUMBER, 0, 100000, [](int which) -> void * { return &GetSettings().m_nLeaveAt[which]; } },
    { "dots_counted", VALUE_NUMBER, 0, 100000, [](int which) -> void * { return &GetSettings().m_nEatenFor[which]; } },
};

static const Value STAGE_VALUES[] = {
    { "difficulty", VALUE_NUMBER, 0, 20, [](int which) -> void * { return &GetStageData(which).m_nDifficulty; } },
    { "few_dots_at", VALUE_NUMBER, 0, 100000, [](int which) -> void * { return &GetStageData(which).m_nFewPellets; } },
    { "fewest_dots_at", VALUE_NUMBER, 0, 100000, [](int which) -> void * { return &GetStageData(which).m_nFewestPellets; } },
    { "pinky_after_death", VALUE_NUMBER, 0, 100000, [](int which) -> void * { return &GetStageData(which).m_nPinkyAfterDeath; } },
    { "inky_after_death", VALUE_NUMBER, 0, 100000, [](int which) -> void * { return &GetStageData(which).m_nInkyAfterDeath; } },
    { "clyde_after_death", VALUE_NUMBER, 0, 100000, [](int which) -> void * { return &GetStageData(which).m_nClydeAfterDeath; } },
    { "monsters_rest", VALUE_YES_NO, 0, 1, [](int which) -> void * { return &GetStageData(which).m_bRestMode; } },
    { "fruit_from_nest", VALUE_YES_NO, 0, 1, [](int which) -> void * { return &GetStageData(which).m_bFruitFromNest; } },
    { "scene", VALUE_NUMBER, 0, 3, [](int which) -> void * { return &GetStageData(which).m_nScene; } },
};

template <size_t COUNT>
static const Value &CheckValue(lua_State *state, const Value (&values)[COUNT], int argument)
{
    const char *name = luaL_checkstring(state, argument);
    for (const Value &value : values) {
        if (strcmp(value.m_szName, name) == 0)
            return value;
    }
    luaL_argerror(state, argument, "there is no such value");
    return values[0];
}

static int PushValue(lua_State *state, const Value &value, int which)
{
    void *place = value.m_pFind(which);
    if (value.m_eKind == VALUE_YES_NO) {
        lua_pushboolean(state, *(bool *)place);
        return 1;
    }
    int number = *(int *)place;
    if (value.m_eKind == VALUE_SPEED) {
        number = 0;
        for (unsigned int steps = *(unsigned int *)place; steps != 0; steps >>= 1)
            number += (int)(steps & 1);
    }
    lua_pushinteger(state, number);
    return 1;
}

static int TakeValue(lua_State *state, const Value &value, int which, int argument)
{
    luaL_argcheck(state, value.m_nLeast <= value.m_nMost, argument - 1, "this value can only be read");
    void *place = value.m_pFind(which);
    if (value.m_eKind == VALUE_YES_NO) {
        luaL_checktype(state, argument, LUA_TBOOLEAN);
        *(bool *)place = lua_toboolean(state, argument) != 0;
        return 0;
    }
    lua_Integer number = luaL_checkinteger(state, argument);
    if (number < value.m_nLeast || value.m_nMost < number)
        return luaL_error(state, "%s has to be from %d to %d", value.m_szName, value.m_nLeast, value.m_nMost);
    if (value.m_eKind == VALUE_NUMBER) {
        *(int *)place = (int)number;
        return 0;
    }
    unsigned int steps = 0;         // spread evenly over the 32
    for (int i = 0; i < 32; i++) {
        if ((i + 1) * (int)number / 32 != i * (int)number / 32)
            steps |= 1u << i;
    }
    *(unsigned int *)place = steps;
    return 0;
}

static int Get(lua_State *state)
{
    return PushValue(state, CheckValue(state, GAME_VALUES, 1), 0);
}

static int Set(lua_State *state)
{
    return TakeValue(state, CheckValue(state, GAME_VALUES, 1), 0, 2);
}

static int GetPlayer(lua_State *state)
{
    return PushValue(state, CheckValue(state, PLAYER_VALUES, 1), 0);
}

static int SetPlayer(lua_State *state)
{
    return TakeValue(state, CheckValue(state, PLAYER_VALUES, 1), 0, 2);
}

static int GetMonster(lua_State *state)
{
    int number = luaL_checkoption(state, 1, nullptr, MONSTERS);
    return PushValue(state, CheckValue(state, MONSTER_VALUES, 2), number);
}

static int SetMonster(lua_State *state)
{
    int number = luaL_checkoption(state, 1, nullptr, MONSTERS);
    return TakeValue(state, CheckValue(state, MONSTER_VALUES, 2), number, 3);
}

// from 0
static int CheckStage(lua_State *state, int argument)
{
    lua_Integer stage = luaL_checkinteger(state, argument);
    int stages = CProgressData::GetInstance()->m_nStages;
    luaL_argcheck(state, 1 <= stage && stage <= (stages == -1 ? 256 : stages), argument, "there is no such stage");
    return (int)stage - 1;
}

static int GetStage(lua_State *state)
{
    int stage = CheckStage(state, 1);
    return PushValue(state, CheckValue(state, STAGE_VALUES, 2), stage);
}

static int SetStage(lua_State *state)
{
    int stage = CheckStage(state, 1);
    return TakeValue(state, CheckValue(state, STAGE_VALUES, 2), stage, 3);
}

// the names for one of the four pairs of functions above
static int Values(lua_State *state)
{
    static const char *const kinds[] = { "game", "player", "monster", "stage", nullptr };
    int kind = luaL_checkoption(state, 1, "game", kinds);
    static const Value *const lists[] = { GAME_VALUES, PLAYER_VALUES, MONSTER_VALUES, STAGE_VALUES };
    static const int counts[] = { sizeof(GAME_VALUES) / sizeof(Value), sizeof(PLAYER_VALUES) / sizeof(Value),
                                  sizeof(MONSTER_VALUES) / sizeof(Value), sizeof(STAGE_VALUES) / sizeof(Value) };
    lua_createtable(state, counts[kind], 0);
    for (int i = 0; i < counts[kind]; i++) {
        lua_pushstring(state, lists[kind][i].m_szName);
        lua_rawseti(state, -2, i + 1);
    }
    return 1;
}

// ---------------------------------------------------------------- the stages

// Goes on as if the last dot was eaten; to the next stage, or to this one.
static int FinishStage(lua_State *state)
{
    int next = lua_isnoneornil(state, 1) ? 0 : CheckStage(state, 1) + 1;
    CGameSettings &settings = GetSettings();
    bool playing = settings.m_nState == CGameLoop::STATE_PLAYING && !settings.m_Puckman.m_bDead;
    if (playing) {
        Scripts::m_nNextStage = next;
        settings.m_nPelletsEaten = settings.m_nPellets;
    }
    lua_pushboolean(state, playing);
    return 1;
}

// for this game, from the next time the stage begins
static int SetStageMaze(lua_State *state)
{
    int stage = CheckStage(state, 1);
    const char *name = luaL_checkstring(state, 2);
    luaL_argcheck(state, !ModFolder::IsMaze(name) || ModFolder::HasMaze(name), 2, "there is no such maze");
    ModFolder::SetMazeName(stage, name);
    return 0;
}

static int SetStageFruit(lua_State *state)
{
    int stage = CheckStage(state, 1);
    const char *name = luaL_checkstring(state, 2);
    lua_Integer points = luaL_checkinteger(state, 3);
    luaL_argcheck(state, 0 <= points && points <= MOST_POINTS, 3, "it is too much");
    for (const auto &fruit : FRUITS) {
        if (strcmp(fruit.name, name) == 0) {
            GetStageData(stage).m_Fruits.assign(1, { NamcoWorksApi::Types::String(fruit.picture), (int)points });
            return 0;
        }
    }
    return luaL_argerror(state, 2, "there is no such fruit");
}

static int LoseLife(lua_State *state)
{
    CGameSettings &settings = GetSettings();
    bool playing = settings.m_nState == CGameLoop::STATE_PLAYING && !settings.m_Puckman.m_bDead && settings.m_nKiller == 0;
    if (playing) {
        settings.m_nKiller = 1;
        settings.m_Puckman.m_bDead = true;
        SoundLoader::GetInstance()->StopAllSounds();
    }
    lua_pushboolean(state, playing);
    return 1;
}

// with the life that is played, and without going on
static int EndGame(lua_State *state)
{
    LoseLife(state);
    if (lua_toboolean(state, -1)) {
        GetSettings().m_nLives = 1;
        CBridge::GetInstance()->m_nContinues = 0;
    }
    return 1;
}

static int Pause(lua_State *)
{
    if (GetSettings().m_nState == CGameLoop::STATE_PLAYING)
        CBridge::GetInstance()->PauseGame();
    return 0;
}

// ---------------------------------------------------------------- the maze

static int Size(lua_State *state)
{
    lua_pushinteger(state, CStageData::GetInstance()->m_nColumns);
    lua_pushinteger(state, CStageData::GetInstance()->m_nRows);
    return 2;
}

// where it is, comes from, or already knows that it goes to
static bool IsOnItsWay(const CGhostAI &monster, CMaze::Point tile)
{
    const CMaze::Point places[] = { monster.m_Tile, monster.m_Next, { monster.m_Next.x - monster.m_Step.x, monster.m_Next.y - monster.m_Step.y },
                                    { monster.m_Next.x + monster.m_NextStep.x, monster.m_Next.y + monster.m_NextStep.y } };
    for (const CMaze::Point &place : places) {
        if (place.x == tile.x && place.y == tile.y)
            return true;
    }
    return false;
}

// A wall, or a road where one was. False where it cannot change: at the edge, at the nest, and where someone is.
static int SetWall(lua_State *state)
{
    int index = CheckPlace(state);
    luaL_checktype(state, 3, LUA_TBOOLEAN);
    bool wall = lua_toboolean(state, 3) != 0;
    CGameSettings &settings = GetSettings();
    GamePage *page = GetPage();
    CMaze::Point tile = CMaze::VRAM2TilePos(index);
    bool possible = page != nullptr && settings.m_Puckman.m_nIndex != index;
    for (int i = 0; i < CGhostAI::COUNT; i++)
        possible = possible && !(settings.m_pGhosts[i].CanGetUpdate() && IsOnItsWay(settings.m_pGhosts[i], tile));
    possible = possible && !(settings.m_bFruitShown && IsOnItsWay(*settings.m_pFruit, tile));
    if ((settings.m_Vram[index] == CProgressData::TILE_WALL) == wall)
        possible = false;
    if (possible && MazeFile::SetWall(*page->m_pMaze, GetColumn(tile.x) - 1, GetRow(tile.y) - 1, wall)) {
        if (CProgressData::IsPellet(settings.m_Vram[index]))
            settings.m_nPellets = settings.m_nPellets - 1;
        unsigned char value = (unsigned char)(wall ? CProgressData::TILE_WALL : CProgressData::TILE_ROAD);
        settings.m_Vram[index] = GetMaze().m_Map[index] = value;
        settings.m_PlayerPellets[index] = CProgressData::TILE_ROAD;
        page->ShowChangedMaze(false);
    } else {
        possible = false;
    }
    lua_pushboolean(state, possible);
    return 1;
}

// of the maze that is played
static int SetColors(lua_State *state)
{
    luaL_checktype(state, 1, LUA_TTABLE);
    GamePage *page = GetPage();
    if (page == nullptr)
        return 0;
    lua_pushnil(state);
    while (lua_next(state, 1) != 0) {
        const char *name = lua_type(state, -2) == LUA_TSTRING ? lua_tostring(state, -2) : "";
        const char *text = lua_type(state, -1) == LUA_TSTRING ? lua_tostring(state, -1) : "";
        unsigned int color = 0;
        bool known = MazeFile::ReadColor(text, color) && MazeFile::SetColor(*page->m_pMaze, name, color);
        if (!known)
            return luaL_error(state, "the color \"%s\" is not known, or not like \"#ffb897\"", name);
        lua_pop(state, 1);
    }
    for (int i = 0; i < 4; i++)
        CStageData::GetInstance()->m_PelletColors[i] = (int)page->m_pMaze->m_PelletColors[i].GetARGB();
    page->ShowChangedMaze(true);
    return 0;
}

// how fast the monsters are on a road: "usual", "slow" or "fast"
static int SetRoad(lua_State *state)
{
    CheckPlace(state);
    static const char *const kinds[] = { "usual", "slow", "fast", nullptr };
    int kind = luaL_checkoption(state, 3, nullptr, kinds);
    short x = (short)(lua_tointeger(state, 1) - 1);
    short y = (short)(lua_tointeger(state, 2) - 1);
    CStageData *stage = CStageData::GetInstance();
    for (std::vector<CStageData::Place> *places : { &stage->m_Slowdowns, &stage->m_Speedups })
        places->erase(std::remove_if(places->begin(), places->end(), [&](const CStageData::Place &place) { return place.x == x && place.y == y; }), places->end());
    if (kind != 0)
        (kind == 1 ? stage->m_Slowdowns : stage->m_Speedups).push_back({ x, y, TILE_ALIGN_NONE });
    return 0;
}

// whether monsters may go into this cell in this direction; blue ones and eyes always do
static int SetNoEntry(lua_State *state)
{
    CheckPlace(state);
    int direction = luaL_checkoption(state, 3, nullptr, DIRECTIONS);
    luaL_checktype(state, 4, LUA_TBOOLEAN);
    short x = (short)(lua_tointeger(state, 1) - 1);
    short y = (short)(lua_tointeger(state, 2) - 1);
    std::vector<CStageData::NoTurn> &list = CStageData::GetInstance()->m_NoTurns;
    list.erase(std::remove_if(list.begin(), list.end(), [&](const CStageData::NoTurn &item) { return item.x == x && item.y == y && item.m_nDirection == direction; }), list.end());
    if (lua_toboolean(state, 4))
        list.push_back({ x, y, (short)direction });
    return 0;
}

// The first direction of the shortest way between two places, and how long it is; nil when there is none.
static int FindWay(lua_State *state)
{
    int from = CheckPlace(state);
    lua_rotate(state, 1, -2);
    int to = CheckPlace(state);
    int length;
    int first = GetMaze().FindWay(from, to, length);
    if (length == -1) {
        lua_pushnil(state);
        return 1;
    }
    if (first == -1)
        lua_pushnil(state);     // it is the same place
    else
        lua_pushstring(state, DIRECTIONS[first]);
    lua_pushinteger(state, length);
    return 2;
}

// ---------------------------------------------------------------- the view

// The middle of what is seen of a large maze. Without a place it follows her again.
static int LookAt(lua_State *state)
{
    if (lua_isnoneornil(state, 1)) {
        Camera::FollowPlayer();
        return 0;
    }
    lua_Number x = luaL_checknumber(state, 1);
    lua_Number y = luaL_checknumber(state, 2);
    Camera::LookAt((float)std::max(-1000.0, std::min(1000.0, x)) - 0.5f, (float)std::max(-1000.0, std::min(1000.0, y)) - 0.5f);
    return 0;
}

// the first column and row that are seen
static int GetCamera(lua_State *state)
{
    lua_pushnumber(state, (lua_Number)Camera::GetColumn() + 1.0);
    lua_pushnumber(state, (lua_Number)Camera::GetRow() + 1.0);
    return 2;
}

// The largest free place beside or below the maze for something of this shape: x, y, width and height as draw_box takes them in the
// view. Nil when there is none.
static int FindRoom(lua_State *state)
{
    lua_Number width = luaL_checknumber(state, 1);
    lua_Number height = luaL_checknumber(state, 2);
    luaL_argcheck(state, 0.01 <= width && width <= 10000.0, 1, "it has to be from 0.01 to 10000");
    luaL_argcheck(state, 0.01 <= height && height <= 10000.0, 2, "it has to be from 0.01 to 10000");
    CBridge *bridge = CBridge::GetInstance();
    CGameLayoutCommon::Rect room;
    if (!bridge->m_pGameLoop->m_Layout.FindRoom((float)width, (float)height, room)) {
        lua_pushnil(state);
        return 1;
    }
    lua_Number size = (lua_Number)bridge->m_nTileSize;
    lua_pushnumber(state, (lua_Number)(room.left - bridge->m_nMazeX) / size + 1.0);
    lua_pushnumber(state, (lua_Number)(room.top - bridge->m_nMazeY) / size + 1.0);
    lua_pushnumber(state, (lua_Number)(room.right - room.left) / size);
    lua_pushnumber(state, (lua_Number)(room.bottom - room.top) / size);
    return 4;
}

static int SetVisible(lua_State *state)
{
    static const char *const parts[] = { "blinky", "pinky", "inky", "clyde", "player", "dots", "fruit", "walls", "score", "lives", "stages", "arrows", nullptr };
    int part = luaL_checkoption(state, 1, nullptr, parts);      // by Effects' numbers
    luaL_checktype(state, 2, LUA_TBOOLEAN);
    Effects::m_bHidden[part] = lua_toboolean(state, 2) == 0;
    return 0;
}

// ---------------------------------------------------------------- the characters

// which way she is to go, as a key does
static int Press(lua_State *state)
{
    CBridge::GetInstance()->m_uKeys = (unsigned int)CBridge::DIRECTION_KEYS[luaL_checkoption(state, 1, nullptr, DIRECTIONS)];
    return 0;
}

// as if she had it: with its points. False when it is not in the maze.
static int CatchMonster(lua_State *state)
{
    int number = luaL_checkoption(state, 1, nullptr, MONSTERS);
    CGameSettings &settings = GetSettings();
    CGhostAI &monster = settings.m_pGhosts[number];
    bool possible = settings.m_nState == CGameLoop::STATE_PLAYING && !settings.m_Puckman.m_bDead && settings.m_nKiller == 0 && settings.m_nCaught == 0 &&
                    monster.CanGetUpdate() && monster.m_eDead == CGhostAI::DEAD_NOT && monster.m_eHome == CGhostAI::HOME_LEFT;
    if (possible) {
        settings.m_nKiller = number + 1;
        monster.m_bPanic = true;
        GetMaze().CatchGhost(number);
    }
    lua_pushboolean(state, possible);
    return 1;
}

// where it goes while it rests
static int SetRest(lua_State *state)
{
    int number = luaL_checkoption(state, 1, nullptr, MONSTERS);
    lua_remove(state, 1);
    GetSettings().m_pGhosts[number].m_Rest = CMaze::VRAM2TilePos(CheckPlace(state));
    return 0;
}

// ---------------------------------------------------------------- sounds

// one of the game's, or a file in mods\sounds; -1 for neither
static int FindSound(const char *name)
{
    for (const auto &sound : SOUNDS) {
        if (strcmp(sound.name, name) == 0)
            return sound.sound;
    }
    if (strchr(name, '.') == nullptr)
        return -1;
    auto known = s_OwnSounds.find(name);
    if (known != s_OwnSounds.end())
        return known->second;
    std::string data;
    int sound = ModFolder::ReadOwnFile("sounds", name, data) ? SoundLoader::GetInstance()->LoadOwn(data) : -1;
    s_OwnSounds[name] = sound;
    return sound;
}

static int CheckSound(lua_State *state)
{
    int sound = FindSound(luaL_checkstring(state, 1));
    luaL_argcheck(state, sound != -1, 1, "there is no such sound");
    return sound;
}

static int PlaySound(lua_State *state)
{
    SoundLoader::GetInstance()->PlaySound(CheckSound(state));
    return 0;
}

static int StopSound(lua_State *state)
{
    if (lua_isnoneornil(state, 1))
        SoundLoader::GetInstance()->StopAllSounds();
    else
        SoundLoader::GetInstance()->StopSound(CheckSound(state));
    return 0;
}

static int IsPlaying(lua_State *state)
{
    lua_pushboolean(state, SoundLoader::GetInstance()->IsSoundPlaying(CheckSound(state)));
    return 1;
}

// how loud it is, whether it goes round, and how high
static int SetSound(lua_State *state)
{
    int sound = CheckSound(state);
    lua_Number volume = luaL_checknumber(state, 2);
    luaL_argcheck(state, 0.0 <= volume && volume <= 2.0, 2, "it has to be from 0 to 2");
    SoundLoader::GetInstance()->SetVolume(sound, (float)volume);
    if (!lua_isnoneornil(state, 3))
        SoundLoader::GetInstance()->SetLoop(sound, lua_toboolean(state, 3) != 0);
    if (!lua_isnoneornil(state, 4)) {
        lua_Number pitch = luaL_checknumber(state, 4);
        luaL_argcheck(state, 0.1 <= pitch && pitch <= 4.0, 4, "it has to be from 0.1 to 4");
        SoundLoader::GetInstance()->SetPitch(sound, (float)pitch);
    }
    return 0;
}

// ---------------------------------------------------------------- drawing

static void CheckDrawing(lua_State *state)
{
    if (Scripts::m_eDrawing == Scripts::DRAW_NOTHING)
        luaL_error(state, "it can only be drawn in on_draw and on_draw_over");
}

// from the table in this argument, if there is one
static Drawing::Style TakeStyle(lua_State *state, int argument)
{
    Drawing::Style style;
    style.m_bInView = Scripts::m_eDrawing == Scripts::DRAW_OVER;
    if (lua_isnoneornil(state, argument))
        return style;
    luaL_checktype(state, argument, LUA_TTABLE);
    lua_getfield(state, argument, "color");
    if (!lua_isnil(state, -1)) {
        const char *text = lua_tostring(state, -1);
        bool known = text != nullptr && MazeFile::ReadColor(text, style.m_uColor);
        luaL_argcheck(state, known, argument, "a color has to be like \"#ffb897\"");
    }
    lua_getfield(state, argument, "opacity");
    lua_getfield(state, argument, "size");
    lua_getfield(state, argument, "angle");
    lua_getfield(state, argument, "small");
    lua_getfield(state, argument, "in_view");
    if (lua_isnumber(state, -5))
        style.m_uColor = (style.m_uColor & 0xffffff) | (unsigned int)(std::max(0.0, std::min(1.0, lua_tonumber(state, -5))) * 255.0) << 24;
    if (lua_isnumber(state, -4))
        style.m_fSize = (float)std::max(0.0, std::min(200.0, lua_tonumber(state, -4)));
    if (lua_isnumber(state, -3))
        style.m_fAngle = (float)std::fmod(lua_tonumber(state, -3), 360.0);
    style.m_bSmall = lua_toboolean(state, -2) != 0;
    if (!lua_isnil(state, -1))
        style.m_bInView = lua_toboolean(state, -1) != 0;
    lua_pop(state, 6);
    return style;
}

static float CheckCoordinate(lua_State *state, int argument)
{
    lua_Number value = luaL_checknumber(state, argument);
    luaL_argcheck(state, -10000.0 <= value && value <= 10000.0, argument, "it is too far away");
    return (float)value;
}

static int DrawText(lua_State *state)
{
    CheckDrawing(state);
    const char *text = luaL_checkstring(state, 1);
    luaL_argcheck(state, strlen(text) <= 200, 1, "it can have at most 200 characters");
    float x = CheckCoordinate(state, 2);
    float y = CheckCoordinate(state, 3);
    Drawing::DrawText(text, x, y, TakeStyle(state, 4));
    return 0;
}

static int DrawBox(lua_State *state)
{
    CheckDrawing(state);
    float x = CheckCoordinate(state, 1);
    float y = CheckCoordinate(state, 2);
    float width = CheckCoordinate(state, 3);
    float height = CheckCoordinate(state, 4);
    Drawing::DrawBox(x, y, width, height, TakeStyle(state, 5));
    return 0;
}

static int DrawPicture(lua_State *state)
{
    CheckDrawing(state);
    const char *name = luaL_checkstring(state, 1);
    float x = CheckCoordinate(state, 2);
    float y = CheckCoordinate(state, 3);
    luaL_argcheck(state, Drawing::DrawPicture(name, x, y, TakeStyle(state, 4)), 1, "there is no such picture");
    return 0;
}

// the names of the game's pictures
static int Pictures(lua_State *state)
{
    static std::vector<std::string> names;      // stays, as Lua can leave this function with a jump
    names = Drawing::GetPictureNames();
    lua_createtable(state, (int)names.size(), 0);
    for (size_t i = 0; i < names.size(); i++) {
        lua_pushstring(state, names[i].c_str());
        lua_rawseti(state, -2, (lua_Integer)i + 1);
    }
    return 1;
}

// ---------------------------------------------------------------- keys, and what is kept

static int KeyDown(lua_State *state)
{
    int key = Scripts::FindKey(luaL_checkstring(state, 1));
    luaL_argcheck(state, key != -1, 1, "there is no such key");
    lua_pushboolean(state, Scripts::IsKeyDown(key));
    return 1;
}

// a number, a text or true and false, also for later games; nil takes it away
static int Save(lua_State *state)
{
    enum { MOST_ITEMS = 1000, LONGEST = 10000 };
    size_t length = 0;
    const char *name = luaL_checklstring(state, 1, &length);
    luaL_argcheck(state, 0 < length && length <= 100, 1, "it has to have from 1 to 100 characters");
    int type = lua_type(state, 2);
    luaL_argcheck(state, type == LUA_TNIL || type == LUA_TNUMBER || type == LUA_TSTRING || type == LUA_TBOOLEAN, 2, "only numbers, texts, true, false and nil can be kept");
    Scripts::Script *script = Scripts::GetScript(state);
    char kind = type == LUA_TNUMBER ? 'n' : type == LUA_TSTRING ? 't' : 'b';
    const char *text = type == LUA_TBOOLEAN ? (lua_toboolean(state, 2) ? "1" : "") : lua_tolstring(state, 2, &length);
    luaL_argcheck(state, text == nullptr || strlen(text) <= LONGEST, 2, "it is too long");
    luaL_argcheck(state, script->m_Data.size() < MOST_ITEMS || script->m_Data.count(name) != 0, 1, "it is too much");
    if (text == nullptr)
        script->m_Data.erase(name);
    else
        script->m_Data[name] = kind + std::string(text);
    script->m_bDataChanged = true;
    return 0;
}

static int Load(lua_State *state)
{
    const char *name = luaL_checkstring(state, 1);
    const Scripts::Script *script = Scripts::GetScript(state);
    auto item = script->m_Data.find(name);
    const char *text = item == script->m_Data.end() ? nullptr : item->second.c_str();
    if (text == nullptr)
        lua_pushnil(state);
    else if (text[0] == 'b')
        lua_pushboolean(state, text[1] != 0);
    else if (text[0] == 't' || lua_stringtonumber(state, text + 1) == 0)
        lua_pushstring(state, text + 1);
    return 1;
}

// all that this one says to the other scripts, which get it in on_message
static int Send(lua_State *state)
{
    luaL_checkany(state, 1);
    luaL_argcheck(state, lua_gettop(state) <= 10, 1, "it can be at most 10 values");
    for (int i = 1; i <= lua_gettop(state); i++) {
        int type = lua_type(state, i);
        luaL_argcheck(state, type == LUA_TNIL || type == LUA_TNUMBER || type == LUA_TSTRING || type == LUA_TBOOLEAN, i, "only numbers, texts, true, false and nil can be sent");
    }
    Scripts::SendMessage(state);
    return 0;
}

static bool PushLibrary(lua_State *state, const char *name)
{
    std::string text;
    if (!ModFolder::ReadOwnFile("lib", std::string(name) + ".lua", text))
        return false;
    lua_pushlstring(state, text.data(), text.size());
    return true;
}

// runs a file of mods\lib in this script, and returns what it returns; once, however often it is asked for
static int Include(lua_State *state)
{
    const char *name = luaL_checkstring(state, 1);
    luaL_argcheck(state, strlen(name) <= 100, 1, "it is too long");
    luaL_getsubtable(state, LUA_REGISTRYINDEX, "included");
    if (lua_getfield(state, -1, name) != LUA_TNIL)
        return 1;
    lua_pop(state, 1);
    luaL_argcheck(state, PushLibrary(state, name), 1, "there is no such file in the folder lib");
    size_t length = 0;
    const char *text = lua_tolstring(state, -1, &length);
    lua_pushfstring(state, "=lib/%s.lua", name);
    if (luaL_loadbufferx(state, text, length, lua_tostring(state, -1), "t") != LUA_OK)
        return lua_error(state);
    lua_pushboolean(state, 1);      // for one that includes itself
    lua_setfield(state, 2, name);
    lua_call(state, 0, 1);
    if (lua_isnil(state, -1)) {
        lua_pop(state, 1);
        lua_pushboolean(state, 1);
    }
    lua_pushvalue(state, -1);
    lua_setfield(state, 2, name);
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

// ---------------------------------------------------------------- the table

void Open(lua_State *state)
{
    static const luaL_Reg game[] = {
        { "score", Score },
        { "add_score", AddScore },
        { "lives", Lives },
        { "set_lives", SetLives },
        { "stage", Stage },
        { "dots_left", DotsLeft },
        { "get", Get },
        { "set", Set },
        { "get_player", GetPlayer },
        { "set_player", SetPlayer },
        { "get_monster", GetMonster },
        { "set_monster", SetMonster },
        { "get_stage", GetStage },
        { "set_stage", SetStage },
        { "values", Values },
        { "finish_stage", FinishStage },
        { "set_stage_maze", SetStageMaze },
        { "set_stage_fruit", SetStageFruit },
        { "lose_life", LoseLife },
        { "end_game", EndGame },
        { "pause", Pause },
        { "size", Size },
        { "get_cell", GetCell },
        { "set_cell", SetCell },
        { "set_wall", SetWall },
        { "set_colors", SetColors },
        { "set_road", SetRoad },
        { "set_no_entry", SetNoEntry },
        { "find_way", FindWay },
        { "player", Player },
        { "move_player", MovePlayer },
        { "press", Press },
        { "monster", Monster },
        { "move_monster", MoveMonster },
        { "turn_monster", TurnMonster },
        { "release_monster", ReleaseMonster },
        { "catch_monster", CatchMonster },
        { "set_rest", SetRest },
        { "frighten", Frighten },
        { "calm", Calm },
        { "fruit", Fruit },
        { "show_fruit", ShowFruit },
        { "hide_fruit", HideFruit }, { "send_fruit", SendFruit },
        { "set_speed", SetSpeed },
        { "set_controls", SetControls },
        { "set_disguise", SetDisguise },
        { "set_visible", SetVisible },
        { "show_text", ShowText },
        { "set_view", SetView },
        { "look_at", LookAt },
        { "camera", GetCamera },
        { "find_room", FindRoom },
        { "draw_text", DrawText },
        { "draw_box", DrawBox },
        { "draw_picture", DrawPicture },
        { "pictures", Pictures },
        { "play_sound", PlaySound },
        { "stop_sound", StopSound },
        { "is_playing", IsPlaying },
        { "set_sound", SetSound },
        { "key_down", KeyDown },
        { "save", Save },
        { "load", Load },
        { "send", Send },
        { "include", Include },
        { nullptr, nullptr },
    };
    lua_register(state, "print", Print);
    luaL_newlib(state, game);
    luaL_getsubtable(state, LUA_REGISTRYINDEX, LUA_LOADED_TABLE);       // where Lua finds the functions' names for its messages
    lua_pushvalue(state, -2);
    lua_setfield(state, -2, "game");
    lua_pop(state, 1);
    lua_setglobal(state, "game");
}

void Forget()
{
    Drawing::Forget();
    Camera::m_nTime = Camera::USUAL_TIME;
    Camera::m_nSteps = Camera::USUAL_STEPS;
    CGhostAI::m_bReturnToView = true;
    CGameLayoutCommon::m_bArrowsFade = true;
    s_OwnSounds.clear();
    if (SoundLoader::GetInstance() != nullptr)
        SoundLoader::GetInstance()->UnloadOwn();
}

}
