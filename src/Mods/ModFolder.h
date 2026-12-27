// New, not in the game: the "mods" folder next to the program, with which a player can change the game without changing the program:
//
//   mods\*.lua          scripts, see Scripts.h
//   mods\mazes\*.json   mazes, see MazeFile.h
//   mods\stages.json    which maze, fruit and difficulty each stage has, in the format of the game's own progress files
//
// Without any of these the game is as it always was. With them it has a save file, scores and achievements of their own. The folder
// is read again for every new game. docs/MODDING.md describes it all.
#pragma once
#include <map>
#include <string>
#include <vector>

class Maze;

class ModFolder
{
public:
    static bool Open(const std::string &folder);    // once, before the game is started; whether there are mods
    static bool IsOpen();
    static bool IsInUse();                          // not in the demo
    static void ReadForNewGame();
    static void RunScripts();                       // as the new game is about to begin
    static const std::string &GetStages();          // the text of stages.json, "" for none
    static bool GetMazeName(int stage, std::string &name);      // without a stages.json the mazes come one after another
    static bool IsMaze(const char *name);                       // one of the folder's, and not one of the .apk's
    static bool LoadMaze(const char *name, Maze &maze);
    static void SetMazeName(int stage, const std::string &name);        // for this game; a script's wish
    static bool HasMaze(const std::string &name);
    static bool ReadOwnFile(const std::string &folder, const std::string &name, std::string &data);     // a script's, in one of the folders of mods
    static void WriteData(const std::string &script, const std::string &text);      // what a script keeps
    static bool WriteOriginals(const std::string &folder);      // the game's own mazes and stages, as a start for new ones

    static void Log(const std::string &text);                   // a line in mods\log.txt
    static void ReportError(const std::string &text);           // the same, and the player is told
    static std::string TakeErrors();                            // what is still to be told

private:
    static bool Find();
    static bool ReadStages();

    static std::string m_sFolder;                   // with a separator at its end; "" when there are no mods
    static std::string m_sStages;
    static std::vector<std::string> m_Scripts;      // the files' names
    static std::map<std::string, std::string> m_Mazes;      // the files' names and texts, in the order of their names
    static std::map<int, std::string> m_Wishes;             // by the stage
    static std::string m_sErrors;
    static size_t m_nLogSize;
};
