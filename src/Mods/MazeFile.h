// New, not in the game: mazes as JSON files that can be written with any text editor. A maze is 31 to 93 rows of 28 to 84 characters; the
// shapes of its walls are worked out here. docs/MODDING.md describes the format.
#pragma once
#include <string>

class Maze;

class MazeFile
{
public:
    enum { COLUMNS = 28, ROWS = 31 };       // at least

    static bool Read(const std::string &text, Maze &maze, std::string &error);     // false with what is wrong with it
    static std::string Write(const Maze &maze);
    // for scripts, in a maze that is played
    static bool SetWall(Maze &maze, int x, int y, bool wall);           // false where it has to stay as it is
    static bool SetColor(Maze &maze, const char *name, unsigned int color);     // false for no such color
    static bool ReadColor(const std::string &text, unsigned int &color);        // "#rrggbb"

    static int GetLine(const char *text, const char *position);     // of a file, from 1
};
