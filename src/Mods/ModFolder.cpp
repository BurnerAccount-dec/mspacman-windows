// New, not in the game: see ModFolder.h.
#include "Mods/ModFolder.h"
#include "Game/Achievements.h"
#include "Game/CBridge.h"
#include "Game/CProgressData.h"
#include "Game/LeaderboardSpecific.h"
#include "Game/Maze.h"
#include "Game/PacManTEWindow.h"
#include "Mods/MazeFile.h"
#include "Mods/Scripts.h"
#include "NamcoWorks/System/Text/JSON.h"
#include "Platform/Log.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#ifdef _WIN32
#include <windows.h>
#else
#include <dirent.h>
#include <sys/stat.h>
#endif

using NamcoWorks::System::JSON::JSONValue;
using NamcoWorksApi::Types::String;

#ifdef _WIN32
static const char SEPARATOR[] = "\\";
#else
static const char SEPARATOR[] = "/";
#endif

std::string ModFolder::m_sFolder;
std::string ModFolder::m_sStages;
std::vector<std::string> ModFolder::m_Scripts;
std::map<std::string, std::string> ModFolder::m_Mazes;
std::map<int, std::string> ModFolder::m_Wishes;
std::string ModFolder::m_sErrors;
size_t ModFolder::m_nLogSize;

// ---------------------------------------------------------------- files

static bool HasExtension(const std::string &name, const char *extension)
{
    size_t length = strlen(extension);
    if (name.size() <= length)
        return false;
    std::string end = name.substr(name.size() - length);
    std::transform(end.begin(), end.end(), end.begin(), [](char c) { return 'A' <= c && c <= 'Z' ? (char)(c + 32) : c; });
    return end == extension;
}

// the names of a folder's files with this extension, sorted
static std::vector<std::string> ListFiles(const std::string &folder, const char *extension)
{
    std::vector<std::string> names;
#ifdef _WIN32
    WIN32_FIND_DATAA file;
    HANDLE search = FindFirstFileA((folder + "*").c_str(), &file);
    if (search == INVALID_HANDLE_VALUE)
        return names;
    do {
        if ((file.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0 && HasExtension(file.cFileName, extension))
            names.push_back(file.cFileName);
    } while (FindNextFileA(search, &file));
    FindClose(search);
#else
    DIR *directory = opendir(folder.c_str());
    if (directory == nullptr)
        return names;
    while (dirent *entry = readdir(directory)) {
        if (HasExtension(entry->d_name, extension))
            names.push_back(entry->d_name);
    }
    closedir(directory);
#endif
    std::sort(names.begin(), names.end());
    return names;
}

// without the mark that some editors put at the start of a text
static bool ReadTextFile(const std::string &path, std::string &text)
{
    text.clear();
    FILE *file = fopen(path.c_str(), "rb");
    if (file == nullptr)
        return false;
    char buffer[4096];
    size_t size;
    while (0 < (size = fread(buffer, 1, sizeof(buffer), file)))
        text.append(buffer, size);
    fclose(file);
    if (text.compare(0, 3, "\xef\xbb\xbf") == 0)
        text.erase(0, 3);
    return true;
}

static bool WriteTextFile(const std::string &path, const std::string &text)
{
    FILE *file = fopen(path.c_str(), "wb");
    if (file == nullptr)
        return false;
    bool written = fwrite(text.data(), 1, text.size(), file) == text.size();
    return fclose(file) == 0 && written;
}

static void MakeFolder(const std::string &path)
{
#ifdef _WIN32
    CreateDirectoryA(path.c_str(), nullptr);
#else
    mkdir(path.c_str(), 0755);
#endif
}

// ---------------------------------------------------------------- what is told

void ModFolder::Log(const std::string &text)
{
    enum { LARGEST_LOG = 1 << 20 };     // a script that writes in every frame does not fill the disk
    _nwKrnOutPrintfI("%s\n", text.c_str());
    if (m_sFolder.empty() || LARGEST_LOG < m_nLogSize)
        return;
    FILE *file = fopen((m_sFolder + "log.txt").c_str(), "ab");
    if (file == nullptr)
        return;
    fprintf(file, "%s\r\n", text.c_str());
    fclose(file);
    m_nLogSize += text.size() + 2;
}

void ModFolder::ReportError(const std::string &text)
{
    Log(text);
    m_sErrors += (m_sErrors.empty() ? "" : "\n\n") + text;
}

std::string ModFolder::TakeErrors()
{
    std::string errors;
    errors.swap(m_sErrors);
    return errors;
}

// ---------------------------------------------------------------- the folder

bool ModFolder::Find()
{
    m_Scripts = ListFiles(m_sFolder, ".lua");
    m_Mazes.clear();
    std::string mazes = m_sFolder + "mazes" + SEPARATOR;
    for (const std::string &name : ListFiles(mazes, ".json"))
        ReadTextFile(mazes + name, m_Mazes[name]);
    ReadTextFile(m_sFolder + "stages.json", m_sStages);
    return !m_Scripts.empty() || !m_Mazes.empty() || !m_sStages.empty();
}

bool ModFolder::Open(const std::string &folder)
{
    m_sFolder = folder + SEPARATOR;
    if (!Find()) {
        m_sFolder.clear();
        return false;
    }
    PacManTEWindow::m_szSaveFile = "mods.sav";
    LeaderboardSpecific::m_szFileName = "mods_scores.sav";
    Achievements::m_szFileName = "mods_achievements.sav";
    return true;
}

bool ModFolder::IsOpen()
{
    return !m_sFolder.empty();
}

bool ModFolder::IsInUse()
{
    return IsOpen() && !CBridge::GetInstance()->m_bDemo;
}

void ModFolder::ReadForNewGame()
{
    if (!IsOpen())
        return;
    WriteTextFile(m_sFolder + "log.txt", "");
    m_nLogSize = 0;
    Scripts::Clear();       // what they keep is written now
    Find();
    m_Wishes.clear();
    if (!m_sStages.empty() && !ReadStages())
        m_sStages.clear();
    for (const auto &file : m_Mazes) {      // all of them now, so that a mistake is not only seen in the stage that has it
        Maze maze;
        std::string error;
        if (!MazeFile::Read(file.second, maze, error))
            ReportError("mazes" + std::string(SEPARATOR) + file.first + ": " + error + ".");
        else
            Log("mazes" + std::string(SEPARATOR) + file.first + " is fine.");
    }
}

void ModFolder::RunScripts()
{
    for (const std::string &name : m_Scripts) {
        std::string text;
        ReadTextFile(m_sFolder + name, text);
        Scripts::Add(name, text);
    }
}

// ---------------------------------------------------------------- stages and mazes

// "" is for the one that all stages have
static bool CheckFruit(const std::string &name)
{
    static const char *const names[] = { "", "RANDOM_FRUIT", "ID1_CHERRIES", "ID2_STRAWBERRY", "ID3_PEACH", "ID4_APPLE", "ID6_PRETZEL", "ID7_PEAR",
                                         "ID8_BANANA" };
    for (const char *known : names) {
        if (name == known)
            return true;
    }
    ModFolder::ReportError("stages.json: there is no fruit \"" + name + "\".");
    return false;
}

// whether it can be used, and has only mazes that are there
bool ModFolder::ReadStages()
{
    JSONValue root;
    const char *end = nullptr;
    if (!JSONValue::Parse(m_sStages.c_str(), root, &end)) {
        ReportError("stages.json: it is not proper JSON; see around line " + std::to_string(MazeFile::GetLine(m_sStages.c_str(), end)) + ".");
        return false;
    }
    const JSONValue *stages = root.GetItem("MAZE_PER_STAGE");
    if (stages == nullptr || stages->m_Items.empty()) {
        ReportError("stages.json: there is no \"MAZE_PER_STAGE\", the list of the stages.");
        return false;
    }
    int number = root.GetInt("NUMBER_OF_STAGES", 256);
    if (number != -1 && (number < 1 || 256 < number)) {
        ReportError("stages.json: \"NUMBER_OF_STAGES\" has to be from 1 to 256, or -1 for a game without an end.");
        return false;
    }
    if (root.GetInt("MAZE_PER_STAGE_LOOP_FROM_ID", 0) < 0 || root.GetInt("START_NUMBER_OF_LIVES", 3) < 1) {
        ReportError("stages.json: \"MAZE_PER_STAGE_LOOP_FROM_ID\" has to be at least 0, and \"START_NUMBER_OF_LIVES\" at least 1.");
        return false;
    }
    if (!CheckFruit(root.GetString("GLOBAL_FRUIT_NAME", "")))
        return false;
    for (const char *list : { "MAZE_PER_STAGE", "SPECIAL_STAGES_MAZES", "GLOBAL_FRUIT_ARRAY_RANDOM" }) {
        const JSONValue *items = root.GetItem(list);
        for (size_t i = 0; items != nullptr && i < items->m_Items.size(); i++) {
            std::string name = items->m_Items[i].second.GetString("NAME", "");
            if (!CheckFruit(items->m_Items[i].second.GetString("FRUIT_NAME", "")))
                return false;
            int scene = items->m_Items[i].second.GetInt("COFFEEBREAK_TYPE", 0);
            if (scene < 0 || 3 < scene) {
                ReportError("stages.json: \"COFFEEBREAK_TYPE\" has to be from 0 to 3.");
                return false;
            }
            if (IsMaze(name.c_str()) && m_Mazes.count(name) == 0) {
                ReportError("stages.json: there is no maze \"" + name + "\" in the folder mazes.");
                return false;
            }
        }
    }
    return true;
}

const std::string &ModFolder::GetStages()
{
    return m_sStages;
}

bool ModFolder::GetMazeName(int stage, std::string &name)
{
    if (!IsInUse())
        return false;
    auto wish = m_Wishes.find(stage);
    if (wish != m_Wishes.end()) {
        name = wish->second;
        return true;
    }
    if (!m_sStages.empty() || m_Mazes.empty())
        return false;
    auto maze = m_Mazes.begin();
    std::advance(maze, stage % (int)m_Mazes.size());
    name = maze->first;
    return true;
}

void ModFolder::SetMazeName(int stage, const std::string &name)
{
    m_Wishes[stage] = name;
}

bool ModFolder::HasMaze(const std::string &name)
{
    return m_Mazes.count(name) != 0;
}

// only names without a folder, so that a script stays in its own
static bool IsPlainName(const std::string &name)
{
    static const char allowed[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-. ";
    return !name.empty() && name.size() <= 100 && name[0] != '.' && name.find_first_not_of(allowed) == std::string::npos;
}

bool ModFolder::ReadOwnFile(const std::string &folder, const std::string &name, std::string &data)
{
    return IsOpen() && IsPlainName(name) && ReadTextFile(m_sFolder + folder + SEPARATOR + name, data);
}

void ModFolder::WriteData(const std::string &script, const std::string &text)
{
    if (!IsOpen())
        return;
    MakeFolder(m_sFolder + "data");
    WriteTextFile(m_sFolder + "data" + SEPARATOR + script + ".txt", text);
}

bool ModFolder::IsMaze(const char *name)
{
    return HasExtension(name, ".json");
}

// the mistakes in it were told as the folder was read
bool ModFolder::LoadMaze(const char *name, Maze &maze)
{
    std::string error;
    auto file = m_Mazes.find(name);
    return file != m_Mazes.end() && MazeFile::Read(file->second, maze, error);
}

// the game has to be started, for the files in the .apk
bool ModFolder::WriteOriginals(const std::string &folder)
{
    static const char *const kinds[] = { "easy", "normal", "original" };
    std::string base = folder + SEPARATOR + "originals" + SEPARATOR;
    MakeFolder(folder);
    MakeFolder(base);
    CProgressData *current = CProgressData::m_pInstance;
    bool written = true;
    for (const char *kind : kinds) {
        CProgressData progress;
        std::string text;
        std::string name = std::string("generic/progress_info/progress_classic_") + kind + ".txt";
        written = progress.LoadProgressFromFile(name.c_str(), &text) && WriteTextFile(base + "stages_" + kind + ".json", text) && written;
        for (const String &mazeName : progress.m_Mazes) {
            Maze maze;
            std::string file = mazeName.c_str();
            file = file.substr(file.find_last_of('/') + 1);
            file = file.substr(0, file.find_last_of('.')) + ".json";
            written = maze.Load(mazeName) && WriteTextFile(base + file, MazeFile::Write(maze)) && written;
        }
    }
    CProgressData::m_pInstance = current;
    return written;
}
