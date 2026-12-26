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
#include "Game/GamePage.h"
#include "Game/LeaderboardSpecific.h"
#include "Game/Maze.h"
#include "Game/PacManTEAPP.h"
#include "Game/PacManTEWindow.h"
#include "Game/ResourcesPool.h"
#include "Game/TitlePage.h"
#include "Mods/Effects.h"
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
    refused = Refused(maze, "X............##............X", "X............##...........X", "row 2 has 27 characters") && refused;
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
    check(LogHas("'game.get_cell' (the columns are from 1 to 28") && LogHas("invalid option 'sue'") && LogHas("from 0 to 99") && LogHas("no such sound") &&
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
              LogHas("from 0.25 to 3") && LogHas("invalid option 'up'") && LogHas("no such picture") && LogHas("at most 200"),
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

static void ExamplesPlay(const std::string &examples, CGameSettings &game, CMaze &maze)
{
    for (const char *name : { "stages.json", "example.lua", "mazes/garden.json", "mazes/night.json" })
        Write(name, ReadFile(examples + "/" + name));
    PacManTEWindow::GetInstance()->SetCurrentLevel(PacManTEWindow::EncodeValue(200));     // there are not so many
    StartGame();
    PlayUntilStart(game);
    std::string errors = ModFolder::TakeErrors();
    printf("%s", errors.c_str());
    check(errors.empty() && game.m_nLevel == 2 && game.m_nLives == 4 && CProgressData::GetInstance()->GetMazeName(2) == "generic/mazes/mspacman_nbnr_03.xml",
          "Stages: read from stages.json, with one of the game's own mazes, and no stage past the last");
    EndGame();
    PacManTEWindow::GetInstance()->SetCurrentLevel(PacManTEWindow::EncodeValue(0));
    GamePage *page = StartGame();
    alone = true;
    for (int stage = 0; stage < 2; stage++) {
        PlayUntilStart(game);
        int dots = game.m_nPellets;
        bool cleared = game.m_nLevel == stage && EatAll(game, maze);
        printf("      stage %d: %d dots, %d points\n", stage + 1, dots, game.m_nScore);
        check(cleared && 150 < dots, stage == 0 ? "Example: the first maze can be cleared" : "Example: and the second, with tunnels at its top and bottom");
        for (int i = 0; i < 3000 && game.m_nLevel == stage; i++)
            Play(16);
    }
    errors = ModFolder::TakeErrors();
    printf("%s", errors.c_str());
    check(page != nullptr && errors.empty(), "Example: the script ran without a mistake");
    EndGame();
}

// the example's script is run with a part before and after it that writes down which functions were used
static void ExampleUsesAll(const std::string &examples, CGameSettings &game, CMaze &maze)
{
    static const char *const events[] = { "on_stage", "on_stage_cleared", "on_dot", "on_monster", "on_monster_caught", "on_fruit", "on_fruit_eaten",
                                          "on_fruit_left", "on_life_lost", "on_game_over", "on_tick" };
    static const char *const functions[] = { "score", "add_score", "lives", "set_lives", "stage", "dots_left", "get_cell", "set_cell", "player",
                                             "monster", "turn_monster", "release_monster", "frighten", "calm", "show_fruit", "fruit", "hide_fruit",
                                             "play_sound", "set_view", "set_speed", "set_controls", "set_disguise", "show_text", "move_player",
                                             "move_monster" };
    static const char before[] = R"(
        local used, count, known = {}, 0, {}
        local function watch(name, call)
            return function(...)
                if not used[name] then used[name] = true print("used <" .. name .. ">") end
                return call(...)
            end
        end
        for name, call in pairs(game) do known[name] = call count = count + 1 end
        for name, call in pairs(known) do game[name] = watch(name, call) end
        print("there are " .. count .. " functions")
    )";
    std::string after = "\n";
    for (const char *name : events)
        after += std::string(name) + " = watch(\"" + name + "\", " + name + ")\n";
    Write("example.lua", before + ReadFile(examples + "/example.lua") + after);
    PacManTEWindow::GetInstance()->SetCurrentLevel(PacManTEWindow::EncodeValue(0));
    StartGame();
    alone = true;
    PlayUntilStart(game);
    EatAll(game, maze);
    for (int i = 0; i < 3000 && game.m_nLevel == 0; i++)
        Play(16);
    alone = false;
    CStageData::GetInstance()->m_nGhosts = 4;
    PlayUntilStart(game);
    // what would need luck: she catches three monsters after another, then eats a fruit
    maze.StartPower();
    game.m_nPowerLeft = 100000;
    for (int i = 0; i < 3; i++) {
        CGhostAI &monster = game.m_pGhosts[i];
        monster.m_eHome = CGhostAI::HOME_LEFT;
        monster.m_bPanic = true;
        for (int j = 0; j < 200 && monster.m_eDead == CGhostAI::DEAD_NOT; j++) {
            monster.m_Tile = { game.m_Puckman.m_nTileX, game.m_Puckman.m_nTileY };
            Play(16);
        }
    }
    alone = true;
    for (int i = 0; i < 2000 && !LogHas("used <on_fruit_eaten>"); i++) {
        if (!game.m_bFruitShown)
            game.m_pFruit->Appear();
        CBridge::GetInstance()->m_uKeys = i % 40 < 20 ? CBridge::KEY_LEFT : CBridge::KEY_RIGHT;
        game.m_pFruit->m_Tile = { game.m_Puckman.m_nTileX, game.m_Puckman.m_nTileY };
        Play(16);
    }
    alone = false;
    CStageData::GetInstance()->m_nGhosts = 4;
    // and a monster comes across a fruit
    for (int i = 0; i < 2000 && !LogHas("used <hide_fruit>") && game.m_nState == CGameLoop::STATE_PLAYING; i++) {
        if (!game.m_bFruitShown)
            game.m_pFruit->Appear();
        CGhostAI &monster = game.m_pGhosts[CGhostAI::BLINKY];
        if (monster.m_eDead == CGhostAI::DEAD_NOT && !monster.m_bPanic && monster.m_eHome == CGhostAI::HOME_LEFT)
            game.m_pFruit->m_Tile = monster.m_Tile;
        Play(16);
    }
    game.m_uFruitsShown = 0;
    int games = 0;
    int most = game.m_nPellets;
    // steered to the next dot, whatever the monsters do, until all lives are lost, and once more if something is missing
    auto missing = [&]() {
        std::string names;
        for (const char *name : events)
            names += LogHas((std::string("used <") + name + ">").c_str()) ? "" : std::string(" ") + name;
        for (const char *name : functions)
            names += LogHas((std::string("used <") + name + ">").c_str()) ? "" : std::string(" ") + name;
        return names;
    };
    for (; games < 40 && missing() != " on_game_over"; games++) {
        for (int i = 0; i < 40 && game.m_nState != CGameLoop::STATE_ENDED + 1 && game.m_nLevel == 1; i++) {
            EatAll(game, maze);
            most = std::max<int>(most, game.m_nPellets);
            for (int j = 0; j < 400 && game.m_nState != CGameLoop::STATE_PLAYING && game.m_nState != CGameLoop::STATE_ENDED + 1; j++)
                Play(16);
        }
        game.m_nLives = 4;
        if (game.m_nState == CGameLoop::STATE_ENDED + 1)
            CBridge::GetInstance()->ContinueGame();
        game.m_nLevel = 1;
    }
    EndGame();
    std::string errors = ModFolder::TakeErrors();
    std::string names = missing();
    printf("      %d rounds, at most %d dots, not used:%s %s\n", games, most, names.empty() ? " none" : names.c_str(), errors.c_str());
    check(names.empty() && errors.empty() && LogHas("there are 25 functions"), "Example: its script uses every function there is, played with the monsters");
    alone = true;
}

// monsters and she go through the tunnels at the top and the bottom
static void TunnelsWork(CGameSettings &game)
{
    remove((std::string(FOLDER) + "/example.lua").c_str());     // it would move them about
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
    ExamplesPlay(examples, game, maze);
    ExampleUsesAll(examples, game, maze);
    TunnelsWork(game);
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
    for (const char *name : { "/mazes", "/originals", "" })
        rmdir((std::string(FOLDER) + name).c_str());
    delete NamcoWorksApi::Streams::ApkManager::m_pInstance;
    printf("%s\n", failures == 0 ? "All checks passed." : "Some checks failed.");
    return failures == 0 ? 0 : 1;
}
