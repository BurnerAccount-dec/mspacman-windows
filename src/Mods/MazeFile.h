// New, not in the game: mazes as JSON files that can be written with any text editor. A maze is 31 rows of 28 characters; the shapes
// of its walls are worked out here. docs/MODDING.md describes the format.
#pragma once
#include <string>

class Maze;

class MazeFile
{
public:
    enum { COLUMNS = 28, ROWS = 31 };

    static bool Read(const std::string &text, Maze &maze, std::string &error);     // false with what is wrong with it
    static std::string Write(const Maze &maze);
    static int GetLine(const char *text, const char *position);     // of a file, from 1
};
