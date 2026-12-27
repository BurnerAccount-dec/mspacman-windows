// Checks the players' own mazes, stages and scripts:
//
//   modtest "Ms. Pac-Man.apk" examples\mods
//
// It writes a small folder of mods next to where it is started, and deletes it again.
#include "GLRecorder.h"
#include "Play.h"
#include "Game/Achievements.h"
#include "Game/App.h"
#include "Game/CFruitAI.h"
#include "Game/Camera.h"
#include "Game/GamePage.h"
#include "Game/LeaderboardSpecific.h"
#include "Game/Maze.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "Game/ResourcesPool.h"
#include "Game/TitlePage.h"
#include "Mods/Effects.h"
#include "Mods/GameLibrary.h"
#include "Mods/MazeFile.h"
#include "Mods/ModFolder.h"
#include "Mods/Scripts.h"
#include "NamcoWorks/System/Configuration/DeviceProfile.h"
#include "NamcoWorks/System/Reflection/ClassLibrary.h"
#include "NamcoWorksApi/Streams/ApkManager.h"
#include "NamcoWorksApi/Streams/Stream.h"
#include "Platform/AudioMixer.h"
#include "Platform/GLES11.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <set>
#ifdef _WIN32
#include <direct.h>
#define mkdir(path, mode) _mkdir(path)
#define rmdir _rmdir
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

using NamcoWorks::System::Kernel::Root;
using NamcoWorksApi::Types::String;

static const char FOLDER[] = "modtest_mods";

static void Write(const char *name, const std::string &text)
{
    FILE *file = fopen((std::string(FOLDER) + "/" + name).c_str(), "wb");
    if (file != nullptr) {
        fwrite(text.data(), 1, text.size(), file);
        fclose(file);
    }
}

static std::string ReadFile(const std::string &path)
{
    std::string text;
    FILE *file = fopen(path.c_str(), "rb");
    for (int c; file != nullptr && (c = fgetc(file)) != EOF;)
        text += (char)c;
    if (file != nullptr)
        fclose(file);
    return text;
}

static bool LogHas(const char *text)
{
    return ReadFile(std::string(FOLDER) + "/log.txt").find(text) != std::string::npos;
}

static bool Same(const CStageData::Place &a, const CStageData::Place &b)
{
    return a.x == b.x && a.y == b.y && a.m_eAlign == b.m_eAlign;
}

// every one of the game's mazes, written as a file and read again, has the same walls, colours and places
static void OriginalsComeBack()
{
    CStageData *stage = CStageData::GetInstance();
    CProgressData *current = CProgressData::GetInstance();
    std::set<std::string> names;
    for (const char *kind : { "easy", "normal", "original" }) {
        CProgressData progress;
        progress.LoadProgressFromFile((std::string("generic/progress_info/progress_classic_") + kind + ".txt").c_str());
        for (const String &name : progress.m_Mazes)
            names.insert(name.c_str());
    }
    CProgressData::m_pInstance = current;
    int same = 0;
    for (const std::string &name : names) {
        Maze original, again;
        std::string error;
        bool ok = original.Load(String(name.c_str())) && MazeFile::Read(MazeFile::Write(original), again, error);
        for (size_t y = 0; ok && y < 31; y++) {
            for (size_t x = 0; x < 28; x++)
                ok = ok && original.m_Cells[y][x].m_nTile == again.m_Cells[y][x].m_nTile;
        }
        for (int phase = 0; phase < 2 && ok; phase++) {
            ok = original.m_Tileset.m_Colors[phase].size() == again.m_Tileset.m_Colors[phase].size();
            for (size_t i = 0; ok && i < original.m_Tileset.m_Colors[phase].size(); i++) {
                const Tileset::ReplacePair &a = original.m_Tileset.m_Colors[phase][i];
                const Tileset::ReplacePair &b = again.m_Tileset.m_Colors[phase][i];
                ok = a.m_Original.GetARGB() == b.m_Original.GetARGB() && a.m_Replacement.GetARGB() == b.m_Replacement.GetARGB();
            }
        }
        for (size_t i = 0; ok && i < original.m_Tileset.m_Tiles.size(); i++)
            ok = original.m_Tileset.m_Tiles[i].m_sAnimation == again.m_Tileset.m_Tiles[i].m_sAnimation;
        if (ok) {
            stage->ImportDataFromMaze(original);
            CStageData before = *stage;
            stage->ImportDataFromMaze(again);
            ok = before.m_Tiles == stage->m_Tiles && Same(before.m_Pacman, stage->m_Pacman) && Same(before.m_NestDoor, stage->m_NestDoor) &&
                 before.m_nPacmanDirection == stage->m_nPacmanDirection && before.m_nBlinkyDirection == stage->m_nBlinkyDirection &&
                 before.m_nGhosts == stage->m_nGhosts && before.m_Slowdowns.size() == stage->m_Slowdowns.size() &&
                 before.m_NoTurns.empty() && before.m_Speedups.empty() &&
                 memcmp(before.m_PelletColors, stage->m_PelletColors, sizeof(before.m_PelletColors)) == 0;
            for (int i = 1; i < 5; i++)
                ok = ok && Same(before.m_Texts[i], stage->m_Texts[i]);
        }
        CStageData::m_pInstance = stage;        // the copy cleared it
        same += ok ? 1 : 0;
        if (!ok)
            printf("      %s: %s\n", name.c_str(), error.c_str());
    }
    printf("      %d of %d mazes\n", same, (int)names.size());
    check(8 <= names.size() && same == (int)names.size(), "Maze files: each of the game's mazes is the same after it was written and read");
}

// the maze with one thing changed, and what is said about it
static bool Refused(const std::string &maze, const std::string &from, const std::string &to, const char *message)
{
    std::string text = maze;
    size_t at = text.find(from);
    if (at == std::string::npos)
        return false;
    text.replace(at, from.size(), to);
    Maze read;
    std::string error;
    bool refused = !MazeFile::Read(text, read, error) && error.find(message) != std::string::npos;
    printf("      %s%s\n", refused ? "" : "NOT AS EXPECTED: ", error.c_str());
    return refused;
}

static void MistakesAreFound(const std::string &maze)
{
    Maze read;
    std::string error;
    bool good = MazeFile::Read(maze, read, error);
    bool refused = Refused(maze, "\"maze\": [", "\"maze\": ", "proper JSON; see around line");
    refused = Refused(maze, "X............##............X", "X............##...........X", "row 2 has 27 characters, but the first one has 28") && refused;
    refused = Refused(maze, "    \"XXXXXXXXXXXXXXXXXXXXXXXXXXXX\",", "", "from 31 to 93") && refused;
    refused = Refused(maze, "X............##............X", "X............#.............X", "at least two cells thick") && refused;
    refused = Refused(maze, "X............##............X", "X...........####...........X", "more than two cells wide") && refused;
    refused = Refused(maze, "X............##............X", "............##............XX", "row 2, column 1: the tunnel has no other end") && refused;
    refused = Refused(maze, "X............##............X", "X............?#............X", "row 2, column 14: '?' means nothing") && refused;
    refused = Refused(maze, "===--===", "========", "nest has to be there once") && refused;
    refused = Refused(maze, "P", ".", "there has to be one P") && refused;
    refused = Refused(maze, "XXXXXX                XXXXXX", "XX.XXX                XXXXXX", "row 12, column 3: there is no way") && refused;
    refused = Refused(maze, "#1f7a3d", "green", "the color \"wall\"") && refused;
    refused = Refused(maze, "\"monsters\": 4", "\"monsters\": 5", "from 0 to 4") && refused;
    check(good && refused, "Maze files: a good one is read, and each mistake is told with its place");
}

static GamePage *StartGame()
{
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    window->GetGameInstance()->ClearPageHistory();
    window->GetGameInstance()->SetPage(new GamePage(), false);
    for (int i = 0; i < 60; i++)
        Frame();
    return (GamePage *)window->GetGameInstance()->GetPageFromHistory(GamePage::CD);
}

static void EndGame()
{
    GamePage::DoGameResultsImmediateTransition();
    for (int i = 0; i < 60; i++)
        Frame();
    GLRecorderForget();
}

static void PlayUntilStart(CGameSettings &game)
{
    for (int i = 0; i < 1500 && game.m_nState != CGameLoop::STATE_PLAYING; i++)
        Play(16);
}

static void ScriptsWork(CGameSettings &game, CMaze &maze)
{
    Write("test.lua", R"(
game.show_fruit() game.hide_fruit() game.frighten() game.set_cell(5, 5, "road") game.add_score(0)
print("file read", os == nil and io == nil and load == nil and require == nil)
function on_stage(stage) print("stage", stage, game.stage(), game.dots_left(), game.lives()) end
function on_dot(x, y, kind, points)
    if kind == "power" then print("power at", x, y, points) end
    if points == 10 then return 11 end
end
function on_monster(name, state, before) print("monster", name, before, state) end
function on_monster_caught(name, points) print("caught", name, points) return 5000 end
function on_fruit(name, points) print("fruit", name, points) end
function on_fruit_eaten(name, points) print("fruit eaten", name, points) return 777 end
function on_life_lost(lives) print("lives", lives) end
function on_stage_cleared(stage) print("cleared", stage) end
function on_game_over(score) print("over", score) end
local time = 0
function on_tick(ms)
    time = time + ms
    if time > 500 and not tried then
        tried = true
        local p = game.player()
        print("player", p.x, p.y, p.direction)
        print("cells", game.get_cell(1, 1), game.get_cell(2, 2), game.get_cell(2, 3), game.set_cell(1, 1, "dot"), game.set_cell(10, 12, "fast"), game.get_cell(10, 12))
        print("nest", game.monster("clyde").state, game.release_monster("clyde"), game.monster("clyde").x)
        print("fruit", game.show_fruit("pear", 1234), game.show_fruit(), game.fruit().name, game.fruit().points)
        game.frighten(2)
        print("blue", game.monster("blinky").state)
        for _, wrong in ipairs({ { game.get_cell, 29, 1 }, { game.monster, "sue" }, { game.set_lives, 1000 }, { game.play_sound, "x" } }) do
            print("mistake", pcall(table.unpack(wrong)))
        end
        game.set_lives(3) game.play_sound("bonus") game.turn_monster("pinky")
    end
end
)");
    StartGame();
    alone = false;
    PlayUntilStart(game);
    check(LogHas("file read true") && LogHas("stage 1 1 224 "), "Scripts: run for a new game without functions for files, and told of the stage");
    Play(700);
    check(LogHas("player ") && LogHas("cells wall dot power false true fast") && LogHas("nest nest true ") && LogHas("fruit true false pear 1234") &&
              LogHas("blue frightened") && LogHas("monster blinky resting frightened"),
          "Scripts: the maze, the monsters and the fruit are asked for and changed");
    check(LogHas("'game.get_cell' (the maze has no such column") && LogHas("invalid option 'sue'") && LogHas("from 0 to 99") && LogHas("no such sound") &&
              ModFolder::TakeErrors().empty(),
          "Scripts: wrong values are told to the script, which can catch that");

    // the fruit and then a blue monster are put where she is
    game.m_pFruit->m_Tile = { game.m_Puckman.m_nTileX, game.m_Puckman.m_nTileY };
    int before = game.m_nScore;
    game.m_Puckman.m_uSpeeds[0] = game.m_Puckman.m_uSpeeds[1] = ~0u;
    for (int i = 0; i < 60 && game.m_bFruitShown; i++) {
        game.m_pFruit->m_Tile = { game.m_Puckman.m_nTileX, game.m_Puckman.m_nTileY };
        game.m_Puckman.m_uKeys = i % 20 < 10 ? CBridge::KEY_LEFT : CBridge::KEY_RIGHT;
        Play(16);
    }
    check(LogHas("fruit eaten pear 1234") && 777 <= game.m_nScore - before && game.m_nFruitScore == 777, "Scripts: a fruit's points are what the script returns");
    maze.StartPower();
    game.m_pGhosts[0].m_nX = game.m_Puckman.m_nX;
    game.m_pGhosts[0].m_nY = game.m_Puckman.m_nY;
    game.m_pGhosts[0].m_bPanic = true;
    game.m_nPowerLeft = 1000;
    game.m_nGhostsEaten = 0;
    before = game.m_nScore;
    Play(48);
    check(LogHas("caught blinky 200") && 5000 <= game.m_nScore - before && Scripts::m_nCaughtPoints == 5000, "Scripts: and so are a monster's");
    Play(1200);
    check(LogHas("monster blinky frightened eyes"), "Scripts: told of the eyes of a monster that was caught");

    // she is caught: the dot that the script put on an empty road is still there in the next life, and an eaten one is not
    int fast = CMaze::TilePos2VRAM(30 - 10, 12 + 1);
    int lives = game.m_nLives;
    for (int i = 0; i < 4; i++)
        game.m_pGhosts[i].m_bPanic = false;
    game.m_nPowerLeft = 0;
    game.m_Puckman.m_bPower = false;
    int pinky = 1;
    game.m_pGhosts[pinky].m_eHome = CGhostAI::HOME_LEFT;
    game.m_pGhosts[pinky].m_nX = game.m_Puckman.m_nX;
    game.m_pGhosts[pinky].m_nY = game.m_Puckman.m_nY;
    for (int i = 0; i < 1000 && game.m_nLives == lives; i++)
        Play(16);
    Play(500);
    PlayUntilStart(game);
    check(LogHas(("lives " + std::to_string(lives - 1)).c_str()) && game.m_Vram[fast] == CProgressData::TILE_FAST_PELLET,
          "Scripts: told of a life that was lost, and a dot put by a script stays for the next life");
    alone = true;
    before = game.m_nScore;
    bool all = EatAll(game, maze);
    Play(100);
    check(all && LogHas("cleared 1") && LogHas("power at ") && (game.m_nScore - before) % 10 != 0, "Scripts: the stage can be cleared with it, with other points for the dots");
    EndGame();
    check(LogHas("over "), "Scripts: told of the end of the game");
}

// the picture, the time, the keys, the looks and the places
static void EffectsWork(CGameSettings &game)
{
    Write("test.lua", R"(
local step = 0
function on_tick(ms)
    step = step + 1
    if step == 1 then
        game.set_view({ angle = 30, zoom = 99, wave = "x", twist = 0/0, copies = 3, echo = 0.5, colors = 1 })
        game.set_speed(2) game.set_controls("reversed") game.show_text("HELLO", 1)
        game.set_disguise("player", "banana") game.set_disguise("blinky", "player")
        local p, b = game.player(), game.monster("blinky")
        print("moved", game.move_monster("blinky", 2, 30), game.move_player(27, 30), game.move_player(1, 1), game.move_monster("clyde", 2, 30))
        print("now", game.monster("blinky").x, game.monster("blinky").y, game.player().x, game.player().y)
        for _, wrong in ipairs({ { game.set_view, 1 }, { game.set_speed, 9 }, { game.set_controls, "up" }, { game.set_disguise, "inky", "hat" },
                                 { game.show_text, ("x"):rep(201) } }) do
            print("mistake", pcall(table.unpack(wrong)))
        end
    end
end
)");
    StartGame();
    alone = false;
    PlayUntilStart(game);
    Play(32);
    const Effects::View &view = Effects::m_View;
    check(LogHas("moved true true false false") && LogHas("now 2 30 27 30"), "Effects: she and a monster are put into other cells, but not into walls or out of the nest");
    check(view.m_fAngle == 30.0f && view.m_fZoom == 4.0f && view.m_fWave == 0.0f && view.m_fTwist == 0.0f && view.m_nCopies == 3 &&
              LogHas("from 0 to 5") && LogHas("invalid option 'up'") && LogHas("no such picture") && LogHas("at most 200"),
          "Effects: the view is kept within its limits, and wrong values are told");
    CBridge::GetInstance()->HandleNonTouch(CBridge::KEY_LEFT);
    bool reversed = CBridge::GetInstance()->m_uKeys == CBridge::KEY_RIGHT;
    int time = Effects::GetGameTime(16);
    for (int i = 0; i < 20; i++)
        Frame();        // painted, with copies and an echo
    check(reversed && time == 32 && ModFolder::TakeErrors().empty(), "Effects: the keys and the time are changed, and the bent picture is painted");
    EndGame();
    CBridge::GetInstance()->HandleNonTouch(CBridge::KEY_LEFT);
    check(view.IsUsual() && CBridge::GetInstance()->m_uKeys == CBridge::KEY_LEFT && Effects::GetGameTime(16) == 16, "Effects: gone with the end of the game");
    alone = true;
}

static void BadScriptsStop(CGameSettings &game)
{
    Write("test.lua", "function on_tick() local t = nil; t.x = 1 end\n");
    Write("test2.lua", "print('a' \n");
    Write("test3.lua", "function on_stage() while true do pcall(function() while true do end end) end end\n");
    Write("test4.lua", "local t = {} for i = 1, 1e9 do t[i] = ('x'):rep(100000) .. i end\n");
    StartGame();
    PlayUntilStart(game);
    Play(200);
    std::string errors = ModFolder::TakeErrors();
    printf("%s\n", errors.c_str());
    check(errors.find("test.lua:1: attempt to index a nil value") != std::string::npos && errors.find("test2.lua:2:") != std::string::npos &&
              errors.find("takes too long") != std::string::npos && errors.find("not enough memory") != std::string::npos &&
              game.m_nState == CGameLoop::STATE_PLAYING,
          "Scripts: one with a mistake, without an end or too large is stopped and told, and the game goes on");
    EndGame();
    for (const char *name : { "test.lua", "test2.lua", "test3.lua", "test4.lua" })
        remove((std::string(FOLDER) + "/" + name).c_str());
}

static void CopyMod(const std::string &from, const std::vector<const char *> &names)
{
    for (const char *folder : { "mazes", "lib", "pictures", "sounds" })
        mkdir((std::string(FOLDER) + "/" + folder).c_str(), 0755);
    for (const char *name : names)
        Write(name, ReadFile(from + "/" + name));
}

static void StagesWork(CGameSettings &game)
{
    Write("mazes/night.json", "{}");
    Write("stages.json", "{ \"START_NUMBER_OF_LIVES\": 6, \"NUMBER_OF_STAGES\": 3, \"MAZE_PER_STAGE_LOOP_FROM_ID\": 0, \"MAZE_PER_STAGE\": [ "
                         "{ \"NAME\": \"garden.json\" }, { \"NAME\": \"garden.json\" }, { \"NAME\": \"generic/mazes/mspacman_nbnr_03.xml\" } ] }");
    PacManTEWindow::GetInstance()->SetCurrentLevel(PacManTEWindow::EncodeValue(200));     // there are not so many
    StartGame();
    PlayUntilStart(game);
    ModFolder::TakeErrors();        // of the empty maze
    check(game.m_nLevel == 2 && game.m_nLives == 6 && CProgressData::GetInstance()->GetMazeName(2) == "generic/mazes/mspacman_nbnr_03.xml",
          "Stages: read from stages.json, with one of the game's own mazes, and no stage past the last");
    EndGame();
}

// every function, with what it is to do
static void LibraryWorks(CGameSettings &game)
{
    Write("lib/helper.lua", "times = (times or 0) + 1 return { answer = 42 }");
    Write("mazes/night.json", ReadFile("modtest_mods/mazes/garden.json"));
    Write("test2.lua", "function on_message(from, ...) print('got', from, ...) game.send('back') end");
    Write("test.lua", R"(
local function same(name, value, wanted)
    print(value == wanted and "fine" or "WRONG", name, value, wanted)
end
local helper = game.include("helper")
game.include("helper")
same("include", helper.answer + times, 43)
same("kept", game.load("number"), KEPT and 1.5 or nil)
local step = 0
local drawn, seen
function on_message(from, what) same("message", from .. what, "test2.luaback") end
function on_monster_way(name, x, y, direction, tx, ty)
    if name == "blinky" then seen = (seen or 0) + 1 return 1, 1 end
end
function on_direction(direction) if direction == "up" then return false end if direction == "down" then return "left" end end
function on_key(key, pressed) same("on_key", key, "x") return pressed end
function on_touch(x, y, kind) print("touch", math.floor(x + 0.5), math.floor(y + 0.5), kind) return true end
function on_draw()
    drawn = true
    game.draw_text("HELLO", 5, 5, { color = "#ff0000", opacity = 0.5, small = true })
    game.draw_box(5, 5, 2, 2, { color = "#00ff00" })
    game.draw_picture("BLINKY_LEFT_1", 7, 7)
    game.draw_picture("BLINKY_LEFT_1", 9, 7, { size = 0.5 })
    same("no picture", (pcall(game.draw_picture, "nothing", 1, 1)), false)
    same("no own picture", (pcall(game.draw_picture, "nothing.png", 1, 1)), false)
end
function on_draw_over() game.draw_picture("eye.png", 7, 7, { size = 2, angle = 30 }) end
function on_life(lives) print("life", lives) end
function on_play() played = true print("play") end
function on_power() print("power on") end
function on_power_end() print("power off") end
function on_extra_life() print("extra life") end
function on_tick(ms, real)
    step = step + 1
    if step == 1 then
        same("on_play", played, true)       -- for the first life too
        same("find_room", select("#", game.find_room(2, 1)), 4)
        for _, name in ipairs(game.values("game")) do
            local value = game.get(name)
            local ok = pcall(game.set, name, value)
            if not ok and name ~= "dots" and name ~= "dots_eaten" and name ~= "power" and name ~= "power_left" and not name:find("_run") then print("WRONG", name) end
        end
        for _, name in ipairs(game.values("player")) do pcall(game.set_player, name, game.get_player(name)) end
        for _, name in ipairs(game.values("stage")) do game.set_stage(1, name, game.get_stage(1, name)) end
        for _, name in ipairs(game.values("monster")) do game.set_monster("inky", name, game.get_monster("inky", name)) end
        for speed = 0, 32 do game.set_player("speed", speed) if game.get_player("speed") ~= speed then print("WRONG speed", speed) end end
        game.set_player("speed", 16)
        same("set", pcall(game.set, "monsters", 5), false)
        same("set only read", pcall(game.set, "dots", 5), false)
        game.set("power_steps", 77) same("get", game.get("power_steps"), 77)
        local columns, rows = game.size() same("size", columns * 100 + rows, 2831)
        same("set_wall", game.set_wall(4, 4, false), true) same("road", game.get_cell(4, 4), "road")
        same("set_wall back", game.set_wall(4, 4, true), true) same("wall", game.get_cell(4, 4), "wall")
        same("no wall at the edge", game.set_wall(1, 1, false), false)
        same("no wall at the nest", game.set_wall(12, 12, true), false)
        local dots = game.dots_left()
        same("wall on a dot", game.set_wall(3, 6, true), true) same("one dot less", game.dots_left(), dots - 1)
        same("and no wall", game.set_wall(3, 6, false), true) same("no dot", game.get_cell(3, 6), "road")
        local p = game.player() same("no wall on her", game.set_wall(p.x, p.y, true), false)
        game.set_colors({ wall = "#102030", dot = "#405060" }) same("colors", (pcall(game.set_colors, { hat = "#102030" })), false)
        local way, length = game.find_way(2, 2, 5, 2) same("find_way", way .. length, "right3")
        same("no way", game.find_way(2, 2, 1, 1), nil)
        same("tunnel", select(2, game.find_way(1, 15, 28, 15)) < 10, true)
        game.set_road(2, 2, "slow") game.set_road(2, 2, "usual") game.set_no_entry(2, 2, "left", true) game.set_no_entry(2, 2, "left", false)
        game.set_rest("pinky", 2, 2)
        game.look_at(1, 1) game.look_at() same("camera", game.camera(), 1.0)
        game.set_visible("walls", false) game.set_visible("score", false) game.set_visible("walls", true)
        same("sounds", (pcall(game.play_sound, "nothing")), false) same("own sound", (pcall(game.play_sound, "nothing.wav")), false)
        game.set_sound("wobble.wav", 0.5, true) game.play_sound("wobble.wav") game.stop_sound("wobble.wav") same("silent", game.is_playing("siren5"), false)
        same("pictures", #game.pictures() > 50, true)
        same("draw outside", (pcall(game.draw_box, 1, 1, 1, 1)), false)
        game.save("number", 1.5) game.save("text", "a\tb\nc\\") game.save("yes", true) game.save("gone", 1) game.save("gone", nil)
        same("load", game.load("text"), "a\tb\nc\\") same("load yes", game.load("yes"), true) same("load gone", game.load("gone"), nil)
        same("save", (pcall(game.save, "table", {})), false)
        same("key", game.key_down("space"), false) same("no key", (pcall(game.key_down, "hat")), false)
        game.send("hello", 1, true, nil, "x")
        same("frightened", game.get_monster("blinky", "frightened"), false)
        game.set_stage_maze(2, "night.json") same("no maze", (pcall(game.set_stage_maze, 2, "hat.json")), false)
        game.set_stage_fruit(1, "pear", 4321)
        game.press("right")
        game.frighten(0.5)
        local before = game.score()
        game.set("extra_life_score", 1) game.set("extra_lives", 0) game.add_score(5)
        game.set("extra_life_score", 0)
        game.set_player("speed", 0)
    elseif step == 60 then
        game.set_player("speed", 16)
        same("on_monster_way", (seen or 0) > 0, true)
        same("catch", game.catch_monster("blinky"), true)
    elseif step == 200 then
        same("eyes", game.monster("blinky").state == "eyes" or game.monster("blinky").state == "nest", true)
        same("fruit", game.show_fruit(), true) same("stage fruit", game.fruit().name .. game.fruit().points, "pear4321")
        game.set_speed(0)
    elseif step == 210 then
        same("still", ms + real, 16)
        game.set_speed(1)
        same("lose_life", game.lose_life(), true)
        same("not twice", game.lose_life(), false)
    elseif game.lives() == LIVES - 1 and not finished then
        finished = true
        same("drawn", drawn, true)
        same("finish", game.finish_stage(2), true)
    end
end
)");
    std::string text = ReadFile(std::string(FOLDER) + "/test.lua");
    for (int round = 0; round < 2; round++) {       // the second time what was kept is there
        Write("test.lua", std::string("KEPT = ") + (round == 0 ? "false" : "true") + " LIVES = 7\n" + text);
        PacManTEWindow::GetInstance()->SetCurrentLevel(PacManTEWindow::EncodeValue(0));
        StartGame();
        alone = false;
        PlayUntilStart(game);
        for (int i = 0; i < 60; i++) {
            Play(16);
            if (i % 20 == 0)
                Frame();
        }
        CBridge *bridge = CBridge::GetInstance();
        bridge->m_uKeys = 0;
        bridge->HandleNonTouch(CBridge::KEY_UP);
        bool ignored = bridge->m_uKeys == 0;
        bridge->HandleNonTouch(CBridge::KEY_DOWN);
        bool taken = Scripts::OnKey('X', true) && Scripts::IsKeyDown('X') && !Scripts::OnKey('X', false) && !Scripts::IsKeyDown('X');
        bool touched = Scripts::OnTouch((float)(bridge->m_nMazeX + bridge->m_nTileSize * 5 / 2), (float)(bridge->m_nMazeY + bridge->m_nTileSize / 2), "down");
        check(ignored && bridge->m_uKeys == CBridge::KEY_LEFT && taken && touched && LogHas("touch 3 1 down"), "Library: keys and touches go to the scripts first");
        for (int i = 0; i < 1500 && game.m_nLevel == 0; i++)
            Play(16);
        PlayUntilStart(game);
    }
    std::string log = ReadFile(std::string(FOLDER) + "/log.txt");
    for (size_t at = log.find("WRONG"); at != std::string::npos; at = log.find("WRONG", at + 1))
        printf("      %s\n", log.substr(at, log.find('\n', at) - at).c_str());
    std::string errors = ModFolder::TakeErrors();
    printf("%s", errors.c_str());
    check(errors.empty() && log.find("WRONG") == std::string::npos && game.m_nLevel == 1 && LogHas("fine finish"), "Library: every function does what it is to do");
    check(LogHas("got test.lua hello 1") && LogHas("fine message") && LogHas("fine kept 1.5"), "Library: scripts send each other messages, and keep values for the next game");
    check(LogHas("life 6") && LogHas("play") && LogHas("power on") && LogHas("power off") && LogHas("extra life"), "Library: the other events are told");
    EndGame();
    for (const char *name : { "test.lua", "test2.lua", "lib/helper.lua", "data/test.lua.txt" })
        remove((std::string(FOLDER) + "/" + name).c_str());
}

// she is always in the view, which never jumps and never shows what is outside of the maze
static bool ViewFollows(CGameSettings &game, float &lastColumn, float &lastRow, int &wrapped)
{
    const CStageData *stage = CStageData::GetInstance();
    float column = Camera::GetColumn();
    float row = Camera::GetRow();
    float x = (float)(stage->m_nColumns + 2) - (float)game.m_Puckman.m_nX / 8.0f - column;
    float y = (float)game.m_Puckman.m_nY / 8.0f - 2.0f - row;
    bool inView = -2.0f <= x && x <= (float)Camera::COLUMNS + 2.0f && -2.0f <= y && y <= (float)Camera::ROWS + 2.0f;
    wrapped = inView ? 0 : wrapped + 1;     // after a tunnel she can be ahead for a moment
    bool smooth = std::fabs(column - lastColumn) < (wrapped == 0 ? 2.0f : 12.0f) && std::fabs(row - lastRow) < (wrapped == 0 ? 2.0f : 12.0f);
    bool inside = 0.0f <= column && column <= (float)(stage->m_nColumns - Camera::COLUMNS) && 0.0f <= row && row <= (float)(stage->m_nRows - Camera::ROWS);
    lastColumn = column;
    lastRow = row;
    return inside && smooth && wrapped < 60;
}

// the mod for playing: its stages are played to the end
static void ExamplePlays(const std::string &examples, CGameSettings &game, CMaze &maze)
{
    CopyMod(examples, { "stages.json", "example.lua", "mazes/garden.json", "mazes/night.json", "mazes/wide.json", "mazes/tall.json" });
    PacManTEWindow::GetInstance()->SetCurrentLevel(PacManTEWindow::EncodeValue(0));
    StartGame();
    alone = true;
    int stages = CProgressData::GetInstance()->m_nStages;
    int cleared = 0;
    bool follows = true;
    float farthestColumn = 0.0f, farthestRow = 0.0f;
    int stops = 0, jumps = 0;
    bool pixels = true;
    for (int stage = 0; stage < stages; stage++) {
        PlayUntilStart(game);
        Frame();
        float column = Camera::GetColumn(), row = Camera::GetRow();
        int wrapped = 0;
        std::vector<float> way;
        int sinceEdge = 100;
        bool atEdge = false;
        for (int frame = 0; frame < 60000 && game.m_nState == CGameLoop::STATE_PLAYING; frame++) {
            Steer(game, maze);
            Play(16);
            if (game.m_nState == CGameLoop::STATE_PLAYING)
                follows = ViewFollows(game, column, row, wrapped) && follows;
            bool edge = (float)(CStageData::GetInstance()->m_nColumns - Camera::COLUMNS) == column && (float)(CStageData::GetInstance()->m_nRows - Camera::ROWS) == row;
            pixels = pixels && column * 8.0f == std::floor(column * 8.0f) && row * 8.0f == std::floor(row * 8.0f);
            // the way of the last frames, as in most of them it goes on by a pixel or by none
            way.push_back(column + row);
            if (way.size() > 9)
                way.erase(way.begin());
            if (edge && !atEdge && 0.3f < way.back() - way.front())
                stops++;        // at once
            sinceEdge = edge ? 0 : sinceEdge + 1;
            if (sinceEdge == 8 && 0.5f < way.front() - way.back())
                jumps++;        // away from it at once
            atEdge = edge;
            farthestColumn = std::max(farthestColumn, column);
            farthestRow = std::max(farthestRow, row);
            if (frame % 200 == 0)
                Frame();
        }
        bool all = game.m_nLevel == stage && game.m_nPelletsEaten == game.m_nPellets;
        cleared += all ? 1 : 0;
        const CStageData *data = CStageData::GetInstance();
        printf("      stage %d: %dx%d cells, %d dots, %d points\n", stage + 1, data->m_nColumns, data->m_nRows, game.m_nPellets, game.m_nScore);
        for (int i = 0; i < 3000 && (game.m_nLevel == stage || game.m_nState != CGameLoop::STATE_PLAYING) && stage + 1 < stages; i++) {
            Play(16);
            Frame();        // what is drawn with the next maze, before it begins
        }
    }
    std::string errors = ModFolder::TakeErrors();
    printf("%s", errors.c_str());
    printf("      seen as far as column %.2f and row %.2f, %s\n", farthestColumn, farthestRow, follows ? "always with her" : "not always with her");
    check(stages == 4 && cleared == stages && errors.empty(), "Example: all of its stages can be cleared");
    check(follows && farthestColumn == (float)(56 - 28) && farthestRow == (float)(62 - 31) && 0 < stops && jumps == 0 && pixels, "Scrolling: pixel by pixel the view follows her from one edge of a large maze to the other, stops there at once, and leaves it slowly");
    EndGame();
    CBridge::GetInstance()->SetGoToMenu(CBridge::GO_TO_NONE);
}

static int CountCells(const CGameSettings &game, unsigned char tile)
{
    return (int)std::count(game.m_Vram, game.m_Vram + CMaze::GetMapSize(), tile);
}

// a sound an octave lower takes twice as long, and its waves are twice as long
static void PitchWorks(const std::string &file)
{
    std::string data = ReadFile(file);
    int lengths[2] = {}, waves[2] = {};
    for (int i = 0; i < 2; i++) {
        AudioMixer mixer;
        bool loaded = mixer.Load(0, (const unsigned char *)data.data(), data.size(), false, 1.0f);
        mixer.SetPitch(0, i == 0 ? 1.0f : 0.5f);
        mixer.Play(0);
        short last = 0, sample = 0;
        for (; loaded && mixer.IsPlaying(0) && lengths[i] < 2000000; lengths[i]++) {
            mixer.Mix(&sample, 1);
            waves[i] += last < 0 && 0 <= sample ? 1 : 0;
            last = sample;
        }
    }
    check(0 < lengths[0] && lengths[1] == lengths[0] * 2 && 10 < waves[0] && std::abs(waves[0] - waves[1]) <= 1, "Sounds: an octave lower they take twice as long");
}

// from above the nest, about the maze with the pellets growing, and into a power pellet
static void BonusItemsWork(CGameSettings &game)
{
    remove((std::string(FOLDER) + "/example.lua").c_str());
    Write("bonus.lua", "function on_fruit_burst(name, x, y) print('burst', name, game.get_cell(x, y)) end\n"
                       "function on_dot(x, y, kind, points) if kind == 'fat' then print('fat', points, game.get('fat_delay')) end end\n");
    PacManTEWindow::GetInstance()->SetCurrentLevel(PacManTEWindow::EncodeValue(1));
    StartGame();
    alone = false;
    PlayUntilStart(game);
    CMaze &maze = CBridge::GetInstance()->m_pGameLoop->m_Maze;
    CFruitAI &fruit = *game.m_pFruit;
    int powers = CountCells(game, CProgressData::TILE_POWER_PELLET);
    int pellets = game.m_nPellets;
    bool ways = 0 < powers;
    int shortest = 1000000, longest = 0;
    game.m_uFruitsShown = ~0u;
    auto keepAway = [&]() {
        CStageData::GetInstance()->m_nGhosts = 0;
        game.m_Puckman.m_uSpeeds[0] = game.m_Puckman.m_uSpeeds[1] = 0;
        game.m_Puckman.m_nTileX = -40;
    };
    for (int i = 0; i < powers; i++) {
        keepAway();
        ways = ways && fruit.Appear() && !fruit.Appear() && fruit.m_nY == maze.m_GhostStarts[CGhostAI::BLINKY].m_Place.y;
        int time = 0;
        for (; time < 300000 && game.m_bFruitShown; time += 16) {
            keepAway();
            Play(16);
            if (time % 4000 == 0)
                Frame();
            ways = ways && !maze.IsThisTileAWall(fruit.m_Tile.x, fruit.m_Tile.y);
        }
        shortest = std::min(shortest, time);
        longest = std::max(longest, time);
        ways = ways && CountCells(game, CProgressData::TILE_POWER_PELLET) == powers - i - 1 && game.m_nPellets == pellets - i - 1;
        for (int frame = 0; frame < 3; frame++)
            Frame();
    }
    int fat = CountCells(game, CProgressData::TILE_FAT_PELLET);
    printf("      %d bonus items were on their way for %d to %d seconds, and %d of %d dots grew\n", powers, shortest / 1000, longest / 1000, fat, pellets - powers);
    check(ways && 100 < fat && LogHas("burst strawberry road"), "Bonus items: from above the nest, and each takes a power pellet with it");
    // without a power pellet it goes home
    fruit.Appear();
    for (int time = 0; time < 300000 && game.m_bFruitShown; time += 16) {
        keepAway();
        Play(16);
    }
    bool left = !game.m_bFruitShown && game.m_nPellets == pellets - powers;
    maze.SavePelletsConfiguration();
    bool small = std::count(game.m_PlayerPellets, game.m_PlayerPellets + CMaze::GetMapSize(), (unsigned char)CProgressData::TILE_FAT_PELLET) == 0 &&
                 std::count(game.m_PlayerPellets, game.m_PlayerPellets + CMaze::GetMapSize(), (unsigned char)CProgressData::TILE_PELLET) == game.m_nPellets;
    check(left && small, "Bonus items: without a power pellet they go home, and the dots are small again in the next life");
    EndGame();
    // a whole stage with them
    bool low = false, both = false;
    PacManTEWindow::GetInstance()->SetCurrentLevel(PacManTEWindow::EncodeValue(1));
    StartGame();
    PlayUntilStart(game);
    for (int frame = 0; frame < 60000 && game.m_nState == CGameLoop::STATE_PLAYING; frame++) {
        CStageData::GetInstance()->m_nGhosts = 0;
        Steer(game, maze);
        Play(16);
        SoundLoader *sounds = SoundLoader::GetInstance();
        low = low || sounds->IsSoundPlaying(SoundLoader::SOUND_EAT_FAT);
        both = both || (sounds->IsSoundPlaying(SoundLoader::SOUND_EAT_FAT) && sounds->IsSoundPlaying(SoundLoader::SOUND_EAT_CYCLE));
        if (frame == 1500 && !game.m_bFruitShown)
            fruit.Appear();
        if (frame == 1800)
            fruit.GoTo(CMaze::EditorTile2GameTile(1, 1));
    }
    std::string errors = ModFolder::TakeErrors();
    printf("%s", errors.c_str());
    check(game.m_nPelletsEaten == game.m_nPellets && LogHas("fat 20 6") && low && !both && errors.empty(), "Bonus items: a stage can be cleared with them, and the grown dots count double and sound lower");
    EndGame();
    CBridge::GetInstance()->SetGoToMenu(CBridge::GO_TO_NONE);
    remove((std::string(FOLDER) + "/bonus.lua").c_str());
    alone = true;
}

// She is at the left, and the monsters believe that she is far away at the right. For how much of the time each is out of the view,
// in percent, and for how long at once, in seconds, once it was in it.
static int StayAway(CGameSettings &game, bool blue, int &longest, int &arrival)
{
    CMaze &maze = CBridge::GetInstance()->m_pGameLoop->m_Maze;
    int away = 0, times[CGhostAI::COUNT] = {}, frames = 6000;
    bool arrived[CGhostAI::COUNT] = {};
    longest = arrival = 0;
    for (int i = 0; i < CGhostAI::COUNT; i++) {
        CGhostAI &monster = game.m_pGhosts[i];
        monster.m_eHome = CGhostAI::HOME_LEFT;
        monster.m_eDead = CGhostAI::DEAD_NOT;
        monster.m_bPanic = false;
        monster.PlaceAt(CMaze::EditorTile2GameTile(54, i * 9 + 1));
    }
    game.m_nChange = 1;
    game.m_nPowerSteps = 1000000;
    if (blue)
        maze.StartPower();
    for (int i = 0; i < frames; i++) {
        game.m_Puckman.m_uSpeeds[0] = game.m_Puckman.m_uSpeeds[1] = 0;
        game.m_Puckman.m_nTileX = -40;
        game.m_nChangeTime = game.m_nChanges[0] + 1;        // nobody rests
        Play(16);
        for (int m = 0; m < CGhostAI::COUNT; m++) {
            CMaze::Point tile = game.m_pGhosts[m].m_Tile;
            bool seen = Camera::IsCellSeen(CMaze::GetMapColumns() - 3 - tile.x, tile.y - 2, -1.0f);
            if (seen && !arrived[m])
                arrival = std::max(arrival, i * 16 / 1000);
            arrived[m] = arrived[m] || seen;
            times[m] = seen || !arrived[m] ? 0 : times[m] + 1;
            longest = std::max(longest, times[m] * 16 / 1000);
            away += seen ? 0 : 1;
        }
    }
    return away * 100 / (frames * CGhostAI::COUNT);
}

static void MonstersComeBack(CGameSettings &game)
{
    remove((std::string(FOLDER) + "/example.lua").c_str());
    PacManTEWindow::GetInstance()->SetCurrentLevel(PacManTEWindow::EncodeValue(1));
    StartGame();
    alone = false;
    PlayUntilStart(game);
    game.m_uFruitsShown = ~0u;
    CMaze::Point corner = CMaze::EditorTile2GameTile(1, 1);
    game.m_Puckman.PlaceAt(corner.x, corner.y);
    int longest, arrival;
    CGhostAI::m_bReturnToView = false;
    int before = StayAway(game, false, longest, arrival);
    printf("      without coming back they are out of the view for %d%% of the time\n", before);
    CGhostAI::m_bReturnToView = true;
    bool back = 50 < before;
    for (int blue = 0; blue < 2; blue++) {
        int away = StayAway(game, blue == 1, longest, arrival);
        printf("      %s: in the view after %d seconds, then away for %d seconds at most, %d%% of the time in all\n", blue == 1 ? "blue" : "usual", arrival, longest, away);
        back = back && arrival < 25 && longest <= 3 && away < 40;
    }
    check(back && Camera::GetColumn() == 0.0f && ModFolder::TakeErrors().empty(), "Scrolling: monsters outside of the view come back into it");
    EndGame();
    alone = true;
}

// the monsters in the largest maze: never in a wall, and caught ones find their way home
static void LargestMazeWorks(const std::string &largest, CGameSettings &game)
{
    remove((std::string(FOLDER) + "/example.lua").c_str());
    Write("mazes/giant.json", ReadFile(largest));
    Write("stages.json", "{ \"MAZE_PER_STAGE\": [ { \"NAME\": \"giant.json\" } ] }");
    PacManTEWindow::GetInstance()->SetCurrentLevel(PacManTEWindow::EncodeValue(0));
    StartGame();
    alone = false;
    PlayUntilStart(game);
    CMaze &maze = CBridge::GetInstance()->m_pGameLoop->m_Maze;
    for (int i = 0; i < CGhostAI::COUNT; i++)
        game.m_nLeaveAt[i] = 0;
    CMaze::Point corner = CMaze::EditorTile2GameTile(1, 1);
    game.m_Puckman.PlaceAt(corner.x, corner.y);
    bool walls = false;
    int home = 0;
    for (int i = 0; i < 30000; i++) {
        game.m_Puckman.m_uSpeeds[0] = game.m_Puckman.m_uSpeeds[1] = 0;
        game.m_Puckman.m_nTileX = -40;      // looked for far away, so that nobody has her
        game.m_Puckman.m_nX = game.m_Puckman.m_nY = -1000;
        Play(16);
        if (i == 6000) {
            for (int m = 0; m < CGhostAI::COUNT; m++) {
                CMaze::Point corner = CMaze::EditorTile2GameTile(m % 2 == 0 ? 1 : 82, m < 2 ? 1 : 91);
                game.m_pGhosts[m].PlaceAt(corner);
                game.m_pGhosts[m].m_bPanic = true;
                game.m_pGhosts[m].m_eDead = CGhostAI::DEAD_TO_DOOR;
            }
        }
        for (int m = 0; m < CGhostAI::COUNT; m++) {
            const CGhostAI &monster = game.m_pGhosts[m];
            if (monster.m_eHome == CGhostAI::HOME_LEFT && monster.m_eDead == CGhostAI::DEAD_NOT)
                walls = walls || maze.IsThisTileAWall(monster.m_nX / 8, monster.m_nY / 8);
            if (i > 6000 && (home >> m & 1) == 0 && monster.m_eDead == CGhostAI::DEAD_NOT) {
                home |= 1 << m;
                printf("      %s's eyes were home after %d seconds\n", GameLibrary::MONSTERS[m], (i - 6000) * 16 / 1000);
            }
        }
    }
    for (int i = 0; i < 10; i++)
        Frame();
    check(game.m_nPellets > 1500 && !walls && home == 15 && ModFolder::TakeErrors().empty(), "The largest maze: the monsters find their ways in it");
    EndGame();
    alone = true;
}

static void ToldInGuide(const std::string &guide, const std::string &name, std::string &missing)
{
    if (guide.find(name + "(") == std::string::npos)
        missing += " " + name;
}

static std::string NotUsed(const std::string &log, const char *const *events, size_t count)
{
    std::string names;
    for (size_t at = log.find("has <"); at != std::string::npos; at = log.find("has <", at + 1)) {
        std::string name = log.substr(at + 5, log.find('>', at) - at - 5);
        if (log.find("used <" + name + ">") == std::string::npos && (names + " ").find(" " + name + " ") == std::string::npos)
            names += " " + name;
    }
    for (size_t i = 0; i < count; i++) {
        if (log.find(std::string("used <") + events[i] + ">") == std::string::npos)
            names += std::string(" ") + events[i];
    }
    return names;
}

// the mad mod is run with a part before and after it that writes down which functions were used
static void MadnessUsesAll(const std::string &madness, const std::string &guide, CGameSettings &game)
{
    static const char *const events[] = { "on_stage", "on_stage_cleared", "on_life", "on_play", "on_dot", "on_power", "on_power_end", "on_monster", "on_monster_way",
                                          "on_monster_caught", "on_fruit", "on_fruit_eaten", "on_fruit_burst", "on_fruit_left", "on_extra_life", "on_life_lost", "on_game_over",
                                          "on_game_won", "on_pause", "on_resume", "on_tick", "on_draw", "on_draw_over", "on_direction", "on_key", "on_touch",
                                          "on_message" };
    static const char before[] = R"(
        local used, known = {}, {}
        local function watch(name, call)
            return function(...)
                if not used[name] then used[name] = true print("used <" .. name .. ">") end
                return call(...)
            end
        end
        for name, call in pairs(game) do known[name] = call print("has <" .. name .. ">") end
        for name, call in pairs(known) do game[name] = watch(name, call) end
    )";
    std::string after = "\n";
    for (const char *name : events)
        after += std::string(name) + " = watch(\"" + name + "\", " + name + ")\n";
    CopyMod(madness, { "stages.json", "witness.lua", "lib/words.lua", "pictures/eye.png", "sounds/wobble.wav", "mazes/garden.json", "mazes/night.json",
                       "mazes/wide.json", "mazes/tall.json", "mazes/giant.json" });
    Write("madness.lua", before + ReadFile(madness + "/madness.lua") + after);
    remove((std::string(FOLDER) + "/data/madness.lua.txt").c_str());       // its best score, from another run
    CBridge *bridge = CBridge::GetInstance();
    std::string log, errors;
    alone = false;
    std::string names;
    // its last stage first, to win; then from the first one until it is over, until chance has brought everything
    for (int round = 0; round < 3 || (round < 15 && !names.empty()); round++) {
        PacManTEWindow::GetInstance()->SetCurrentLevel(PacManTEWindow::EncodeValue(round % 3 == 0 ? 4 : 0));
        StartGame();
        PlayUntilStart(game);
        int fruit = 0;
        for (int i = 0; i < 12000 && game.m_nState != CGameLoop::STATE_ENDED + 1; i++) {
            if (i % 50 == 0)
                bridge->HandleNonTouch((unsigned int)CBridge::DIRECTION_KEYS[i / 50 % 4]);
            if (i % 40 == 0) {
                Frame();
                Scripts::OnTouch(300.0f, 300.0f, "down");
                Scripts::OnKey('A' + i / 40 % 8, true);
            }
            if (game.m_bFruitShown && game.m_nState == CGameLoop::STATE_PLAYING && i % 60 == 0) {      // she gets each of them once
                static const int numbers[] = { 0, 1, 2, 3, 5, 6, 7 };
                game.m_nFruit = numbers[fruit++ % 7];
                game.m_pFruit->m_Tile = { game.m_Puckman.m_nTileX, game.m_Puckman.m_nTileY };
            }
            if (i % 60 == 30 && game.m_nState == CGameLoop::STATE_PLAYING && !game.m_Puckman.m_bDead) {       // and monsters
                bridge->m_pGameLoop->m_Maze.StartPower();
                for (int m = 0; m < CGhostAI::COUNT; m++) {
                    CGhostAI &monster = game.m_pGhosts[m];
                    if (m == i / 60 % 4 && monster.m_eHome == CGhostAI::HOME_LEFT && monster.m_eDead == CGhostAI::DEAD_NOT)
                        monster.m_Tile = { game.m_Puckman.m_nTileX, game.m_Puckman.m_nTileY };
                }
            }
            for (int m = 0; m < CGhostAI::COUNT && game.m_bFruitShown && i % 240 < 20; m++) {        // or a monster does
                const CGhostAI &monster = game.m_pGhosts[m];
                if (monster.m_eHome == CGhostAI::HOME_LEFT && monster.m_eDead == CGhostAI::DEAD_NOT && !monster.m_bPanic)
                    game.m_pFruit->m_Tile = monster.m_Tile;
            }
            if (game.m_bFruitShown && i % 240 == 130) {     // or a power pellet
                const unsigned char *power = std::find(game.m_Vram, game.m_Vram + CMaze::GetMapSize(), (unsigned char)CProgressData::TILE_POWER_PELLET);
                if (power != game.m_Vram + CMaze::GetMapSize()) {
                    CMaze::Point tile = CMaze::VRAM2TilePos((int)(power - game.m_Vram));
                    game.m_pFruit->m_Tile = tile;
                    game.m_pFruit->m_nX = tile.x * 8 + 2;
                    game.m_pFruit->m_nY = tile.y * 8 + 2;
                }
            }
            if (i == 3000) {
                Scripts::OnKey('P', true);      // a pause, and on
                bridge->SetGoToMenu(CBridge::GO_TO_NONE);
                bridge->m_nResumeTime = 16;
            }
            if (i < 6000 && round % 3 < 2)
                game.m_nLives = std::max(game.m_nLives, 3);
            if (i == 5000 && round % 3 == 1)
                Scripts::OnKey('N', true);
            if (i == 9000)
                Scripts::OnKey('K', true);
            if (5000 <= i && i % 25 == 0 && round % 3 == 0)      // when she is not caught at that moment
                Scripts::OnKey('N', true);
            if (i == 11000) {
                Scripts::OnKey(0x10, true);
                Scripts::OnKey('Q', true);
                Scripts::ForgetKeys();
            }
            Play(16);
            if (bridge->m_eGoToMenu == CBridge::GO_TO_GAME_WON)
                break;
        }
        bridge->SetGoToMenu(CBridge::GO_TO_NONE);
        EndGame();
        errors += ModFolder::TakeErrors();
        log += ReadFile(std::string(FOLDER) + "/log.txt");
        names = NotUsed(log, events, sizeof(events) / sizeof(events[0]));
    }
    std::string untold;
    std::set<std::string> functions;
    for (size_t at = log.find("has <"); at != std::string::npos; at = log.find("has <", at + 1))
        functions.insert(log.substr(at + 5, log.find('>', at) - at - 5));
    for (const std::string &name : functions)
        ToldInGuide(guide, "game." + name, untold);
    for (const char *name : events)
        ToldInGuide(guide, name, untold);
    printf("      %d functions, not used:%s\n%s\n", (int)functions.size(), names.empty() ? " none" : names.c_str(), errors.c_str());
    check(names.empty() && functions.size() == 66 && errors.empty(), "Madness: it uses every function and every event there is");
    printf("      not in the guide:%s\n", untold.empty() ? " nothing" : untold.c_str());
    check(untold.empty(), "The guide tells of every function and every event");
    for (const char *name : { "madness.lua", "witness.lua", "lib/words.lua", "pictures/eye.png", "sounds/wobble.wav", "mazes/wide.json", "mazes/tall.json",
                              "mazes/giant.json", "data/madness.lua.txt" })
        remove((std::string(FOLDER) + "/" + name).c_str());
    alone = true;
}

// monsters and she go through the tunnels at the top and the bottom
static void TunnelsWork(const std::string &examples, CGameSettings &game)
{
    CopyMod(examples, { "mazes/garden.json", "mazes/night.json" });
    Write("stages.json", "{ \"MAZE_PER_STAGE\": [ { \"NAME\": \"garden.json\" }, { \"NAME\": \"night.json\" } ] }");
    PacManTEWindow::GetInstance()->SetCurrentLevel(PacManTEWindow::EncodeValue(1));
    StartGame();
    alone = true;
    PlayUntilStart(game);
    CPuckmanAI &player = game.m_Puckman;
    CMaze::Point start = CMaze::EditorTile2GameTile(12, 3);
    player.m_nX = start.x * 8 + 4;
    player.m_nY = start.y * 8 + 4;
    CBridge::GetInstance()->HandleNonTouch(CBridge::KEY_UP);
    bool through = false;
    for (int i = 0; i < 300 && !through; i++) {
        Play(16);
        through = CMaze::EditorTile2GameTile(12, 28).y == player.m_nTileY;
    }
    check(through, "Tunnels: up through the top and in again at the bottom");
    alone = false;
    CStageData::GetInstance()->m_nGhosts = 4;
    bool walls = false;
    int crossed = 0;
    int before[4] = {};
    for (int i = 0; i < 40000; i++) {
        game.m_Puckman.m_nX = game.m_Puckman.m_nY = -1000;      // she is not found
        game.m_Puckman.m_uSpeeds[0] = game.m_Puckman.m_uSpeeds[1] = 0;
        game.m_Puckman.m_nTileX = 4 + i / 200 % 24;             // but looked for everywhere
        game.m_Puckman.m_nTileY = i / 300 % 2 == 0 ? 0 : 34;
        game.m_nWaited = 0;
        Play(16);
        for (int m = 0; m < 4; m++) {
            const CGhostAI &monster = game.m_pGhosts[m];
            if (monster.m_eHome != CGhostAI::HOME_LEFT)
                continue;
            walls = walls || game.m_Vram[CMaze::TilePos2VRAM(monster.m_nX / 8, monster.m_nY / 8)] == CProgressData::TILE_WALL;
            crossed += 20 < abs(monster.m_Tile.y - before[m]) && before[m] != 0 ? 1 : 0;
            before[m] = monster.m_Tile.y;
        }
    }
    printf("      monsters went through the top or bottom %d times\n", crossed);
    check(!walls && 0 < crossed, "Tunnels: the monsters go through them too, and never into a wall");
    alone = true;
    EndGame();
}

static void MazesWithoutStages(CGameSettings &game)
{
    remove((std::string(FOLDER) + "/stages.json").c_str());
    Write("mazes/zero.json", "{ \"maze\": 1 }");
    PacManTEWindow::GetInstance()->SetCurrentLevel(PacManTEWindow::EncodeValue(0));
    CProgressData *progress = CProgressData::GetInstance();
    StartGame();
    std::string errors = ModFolder::TakeErrors();
    check(progress->GetMazeName(0) == "garden.json" && progress->GetMazeName(1) == "night.json" && progress->GetMazeName(3) == "garden.json" &&
              errors.find("zero.json: there is no \"maze\"") != std::string::npos,
          "Mazes without a stages.json: one after another, and one with a mistake is told");
    EndGame();
    PacManTEWindow::GetInstance()->SetCurrentLevel(PacManTEWindow::EncodeValue(2));
    GamePage *page = StartGame();
    PlayUntilStart(game);
    Maze first;
    first.Load(String(CProgressData::FIRST_MAZE));
    check(page != nullptr && page->m_pMaze->m_Cells[12][5].m_nTile == first.m_Cells[12][5].m_nTile && game.m_nPellets == 224 &&
              !ModFolder::TakeErrors().empty(),
          "Mazes with a mistake: the game's first maze is played instead");
    EndGame();
    Write("stages.json", "{ \"MAZE_PER_STAGE\": [ { \"NAME\": \"none.json\" } ] }");
    StartGame();
    bool told = true;
    static const char *const mistakes[][2] = {
        { "{ \"MAZE_PER_STAGE\": [ { \"FRUIT_NAME\": \"ID5\" } ] }", "no fruit \"ID5\"" },
        { "{ \"MAZE_PER_STAGE\": [ { \"COFFEEBREAK_TYPE\": 4 } ] }", "from 0 to 3" },
        { "{ \"MAZE_PER_STAGE\": [ ] }", "there is no \"MAZE_PER_STAGE\"" },
        { "{ \"NUMBER_OF_STAGES\": 0, \"MAZE_PER_STAGE\": [ { } ] }", "from 1 to 256" },
        { "{\n\"MAZE_PER_STAGE\": [\n{ \"NAME\" \"x\" } ] }", "around line 3" },
        { "{ \"MAZE_PER_STAGE\": [ { \"NAME\": \"none.json\" } ] }", "no maze \"none.json\"" },
    };
    for (const char *const *mistake : mistakes) {
        Write("stages.json", mistake[0]);
        ModFolder::ReadForNewGame();
        told = ModFolder::TakeErrors().find(mistake[1]) != std::string::npos && told;
    }
    check(told && progress->m_Mazes.size() != 1,
          "Stages: each mistake is told, and the game's own stages are kept");
    EndGame();
}

int main(int argc, char **argv)
{
    if (argc < 3) {
        printf("Usage: modtest \"Ms. Pac-Man.apk\" examples/mods\n");
        return 2;
    }
    using NamcoWorks::System::Configuration::DeviceProfile;
    std::string examples = argv[2];
    mkdir(FOLDER, 0755);
    remove((std::string(FOLDER) + "/test.lua").c_str());
    mkdir((std::string(FOLDER) + "/mazes").c_str(), 0755);
    check(!ModFolder::Open(FOLDER) && !ModFolder::IsOpen() && strcmp(PacManTEWindow::m_szSaveFile, "pacman.sav") == 0, "Mods: an empty folder changes nothing");
    Write("test.lua", "");
    check(ModFolder::Open(FOLDER) && strcmp(PacManTEWindow::m_szSaveFile, "pacman.sav") != 0, "Mods: with a script the game has a save file of its own");
    PacManTEWindow::m_szSaveFile = "modtest.sav";     // not the player's own
    LeaderboardSpecific::m_szFileName = "modtest_scores.sav";
    Achievements::m_szFileName = "modtest_achievements.sav";
    NamcoWorksApi::Streams::RMSStream file(PacManTEWindow::m_szSaveFile);
    std::vector<std::string> saves;
    for (const char *name : { "modtest.sav", "modtest_scores.sav", "modtest_achievements.sav" })
        saves.push_back(std::string(file.GetRMSPath().c_str()) + name);
    for (const std::string &save : saves)
        remove(save.c_str());

    RunGLScenario("");      // only puts the stand-in driver in place
    NamcoWorks::System::Reflection::RegisterClasses();
    initApkManager(argv[1]);
    DeviceProfile::SetLanguageCode("EN");
    DeviceProfile::SetCountryCode("US");
    AudioDevice::m_bDisabled = true;
    appInit(600, 1024);
    PacManTEWindow *window = PacManTEWindow::GetInstance();
    for (int i = 0; i < 6000 && window->GetLoadedResourcesCounter() < window->GetResourcesTotalCounter(); i++) {
        Frame();
        Root::SleepThread(10);
    }
    for (int i = 0; i < 2000 && (window->GetGameInstance()->IsLoadingPageVisible() || !window->GetGameInstance()->m_pCurrentPage->IsKindOf(TitlePage::CD)); i++)
        Frame();

    CGameSettings &game = CBridge::GetInstance()->m_Settings;
    CMaze &maze = CBridge::GetInstance()->m_pGameLoop->m_Maze;
    OriginalsComeBack();
    MistakesAreFound(ReadFile(examples + "/mazes/garden.json"));
    bool written = ModFolder::WriteOriginals(FOLDER);
    std::string original = ReadFile(std::string(FOLDER) + "/originals/mspacman_nbnr_01.json");
    printf("%s", original.c_str());
    check(written && !original.empty() && !ReadFile(std::string(FOLDER) + "/originals/stages_original.json").empty() && CProgressData::GetInstance() != nullptr,
          "Mods: the game's own mazes and stages are written as a start for new ones");
    ScriptsWork(game, maze);
    EffectsWork(game);
    BadScriptsStop(game);
    std::string madness = examples + "/../madness";
    CopyMod(examples, { "mazes/garden.json" });
    StagesWork(game);
    CopyMod(madness, { "pictures/eye.png", "sounds/wobble.wav" });
    LibraryWorks(game);
    ExamplePlays(examples, game, maze);
    PitchWorks(madness + "/sounds/wobble.wav");
    BonusItemsWork(game);
    MonstersComeBack(game);
    LargestMazeWorks(examples + "/../../tools/largest.json", game);
    MadnessUsesAll(madness, ReadFile(examples + "/../../docs/MODDING.md"), game);
    TunnelsWork(examples, game);
    MazesWithoutStages(game);

    Root::Shutdown(true);
    UnloadModulesAndProcesses();
    Scripts::Clear();
    for (const std::string &save : saves)
        remove(save.c_str());
    for (const char *name : { "stages.json", "log.txt", "mazes/garden.json", "mazes/night.json", "mazes/zero.json", "originals/stages_easy.json",
                              "originals/stages_normal.json", "originals/stages_original.json" })
        remove((std::string(FOLDER) + "/" + name).c_str());
    for (const char *name : { "01", "01bug", "02a", "02b", "03", "04", "05", "06", "132-33", "134" })
        remove((std::string(FOLDER) + "/originals/mspacman_nbnr_" + name + ".json").c_str());
    remove((std::string(FOLDER) + "/data/madness.lua.txt").c_str());
    for (const char *name : { "/mazes", "/originals", "/lib", "/pictures", "/sounds", "/data", "" })
        rmdir((std::string(FOLDER) + name).c_str());
    delete NamcoWorksApi::Streams::ApkManager::m_pInstance;
    printf("%s\n", failures == 0 ? "All checks passed." : "Some checks failed.");
    return failures == 0 ? 0 : 1;
}
