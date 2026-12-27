// New, not in the game: see MazeFile.h.
#include "Mods/MazeFile.h"
#include "Game/CGameSettings.h"
#include "Game/Maze.h"
#include "NamcoWorks/System/Text/JSON.h"
#include <cstdio>
#include <cstdlib>
#include <vector>

using NamcoWorks::System::JSON::JSONValue;
using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;

// the characters of a maze's rows
enum {
    BORDER = 'X',
    WALL = '#',
    NEST = '=',
    DOOR = '-',
    ROAD = ' ',
    DOT = '.',
    POWER_DOT = 'o',
    FAT_DOT = 'O',
    FAST_DOT = '*',
    SLOW_ROAD = '_',
    SLOW_DOT = ',',
    START = 'P'
};

static const char ROAD_CHARACTERS[] = " .oO*_,P";

// the monsters' nest, with its door in the middle of its top
enum { NEST_WIDTH = 8, NEST_HEIGHT = 5, NEST_LEFT_OF_DOOR = 3 };

// the tiles, as all of the game's own mazes number them
enum { TILE_ROAD = 0, TILE_INTERIOR = 1, TILE_EXTERIOR = 4, TILE_NEST_TOP_LEFT = 37, TILE_NEST_ROAD = 49 };

static const struct { const char *name, *animation; } TILES[] = {
    { "ROAD", "road" }, { "INTERIOR", "interior" }, { "TRANSITIONAL_ADD", "transitional" }, { "TRANSITIONAL_DEL", "transitional" },
    { "EXTERIOR", "exterior" },
    { "DOUBLE_EDGE_TOP_LEFT", "double_edge_topl" }, { "DOUBLE_EDGE_TOP_RIGHT", "double_edge_topr" },
    { "DOUBLE_EDGE_BOTTOM_LEFT", "double_edge_bottoml" }, { "DOUBLE_EDGE_BOTTOM_RIGHT", "double_edge_bottomr" },
    { "DOUBLE_EDGE_BOTTOM", "double_edge_b" }, { "DOUBLE_EDGE_TOP", "double_edge_t" },
    { "DOUBLE_EDGE_LEFT", "double_edge_l" }, { "DOUBLE_EDGE_RIGHT", "double_edge_r" },
    { "DOUBLE_INNER_EDGE_TOP_LEFT", "double_edge_tl" }, { "DOUBLE_INNER_EDGE_TOP_RIGHT", "double_edge_tr" },
    { "DOUBLE_INNER_EDGE_BOTTOM_LEFT", "double_edge_bl" }, { "DOUBLE_INNER_EDGE_BOTTOM_RIGHT", "double_edge_br" },
    { "DOUBLE_EDGE_CORNER_TL_TOP", "double_edge_corner_tl_top" }, { "DOUBLE_EDGE_CORNER_TL_LEFT", "double_edge_corner_tl_left" },
    { "DOUBLE_EDGE_CORNER_TR_TOP", "double_edge_corner_tr_top" }, { "DOUBLE_EDGE_CORNER_TR_RIGHT", "double_edge_corner_tr_right" },
    { "DOUBLE_EDGE_CORNER_BL_BOTTOM", "double_edge_corner_bl_bottom" }, { "DOUBLE_EDGE_CORNER_BL_LEFT", "double_edge_corner_bl_left" },
    { "DOUBLE_EDGE_CORNER_BR_BOTTOM", "double_edge_corner_br_bottom" }, { "DOUBLE_EDGE_CORNER_BR_RIGHT", "double_edge_corner_br_right" },
    { "EDGE_TOP_LEFT", "edge_tl" }, { "EDGE_TOP_RIGHT", "edge_tr" }, { "EDGE_BOTTOM_LEFT", "edge_bl" }, { "EDGE_BOTTOM_RIGHT", "edge_br" },
    { "EDGE_BOTTOM", "edge_b" }, { "EDGE_TOP", "edge_t" }, { "EDGE_LEFT", "edge_l" }, { "EDGE_RIGHT", "edge_r" },
    { "INNER_EDGE_TOP_LEFT", "inner_edge_tl" }, { "INNER_EDGE_TOP_RIGHT", "inner_edge_tr" },
    { "INNER_EDGE_BOTTOM_LEFT", "inner_edge_bl" }, { "INNER_EDGE_BOTTOM_RIGHT", "inner_edge_br" },
    { "NEST_TOP_LEFT", "nest_edge_tl" }, { "NEST_TOP_RIGHT", "nest_edge_tr" }, { "NEST_TOP", "nest_edge_t" },
    { "NEST_BOTTOM_LEFT", "nest_edge_bl" }, { "NEST_BOTTOM_RIGHT", "nest_edge_br" }, { "NEST_BOTTOM", "nest_edge_b" },
    { "NEST_LEFT", "nest_edge_l" }, { "NEST_RIGHT", "nest_edge_r" },
    { "NEST_ENTRY_LEFT", "nest_edge_entry_l" }, { "NEST_ENTRY_RIGHT", "nest_edge_entry_r" },
    { "NEST_DOOR", "nest_door" }, { "NEST_INTERIOR", "road" }, { "NEST_NEAR", "road" },
};

static const int NEST_TILES[NEST_HEIGHT][NEST_WIDTH] = {
    { 37, 39, 45, 47, 47, 46, 39, 38 },
    { 43, 48, 48, 48, 48, 48, 48, 44 },
    { 43, 48, 48, 48, 48, 48, 48, 44 },
    { 43, 48, 48, 48, 48, 48, 48, 44 },
    { 40, 42, 42, 42, 42, 42, 42, 41 },
};

// ---------------------------------------------------------------- the colours

enum { COLOR_WALL, COLOR_LINE, COLOR_DOOR, COLOR_FLASH, COLOR_DOT, COLOR_POWER_DOT, COLOR_FAT_DOT, COLOR_FAST_DOT, COLORS };

static const struct { const char *name; unsigned int missing; } COLOR_NAMES[COLORS] = {
    { "wall", 0xff2121de }, { "line", 0xffffffff }, { "door", 0xffffb8de }, { "flash", 0xffffffff },
    { "dot", 0xffffffff }, { "power_dot", 0xffffffff }, { "fat_dot", 0xffffffff }, { "fast_dot", 0xffffffff },
};

// what the colours of the tiles' picture become; flashing, the walls are black with lines in one colour, and the door is gone
static void SetColors(Maze &maze, const unsigned int colors[COLORS])
{
    static const unsigned int BLACK = 0xff000000, OUTSIDE = 0xff0a0607, NONE = 0;
    const unsigned int pairs[][3] = {
        { 0xffff0000, BLACK, BLACK },                               // the roads
        { 0xff00ff00, colors[COLOR_WALL], BLACK },                  // the walls
        { 0xff00ffff, colors[COLOR_WALL], BLACK },                  // the edges of their lines, inside
        { 0xffff00ff, BLACK, BLACK },                               // and outside
        { 0xff0000ff, colors[COLOR_LINE], colors[COLOR_FLASH] },    // the lines
        { 0xffffff00, colors[COLOR_LINE], colors[COLOR_FLASH] },    // the border's second line
        { 0xff515151, colors[COLOR_WALL], BLACK },                  // and its edge
        { 0xffffffff, colors[COLOR_DOOR], NONE },                   // the nest's door
        { 0xff7f00ff, OUTSIDE, BLACK },                             // outside of the border
    };
    for (int phase = 0; phase < 2; phase++) {
        maze.m_Tileset.m_Colors[phase].clear();
        for (const unsigned int *pair : pairs)
            maze.m_Tileset.m_Colors[phase].push_back({ Color((int)pair[0]), Color((int)pair[1 + phase]) });
    }
    for (int i = 0; i < 4; i++)
        maze.m_PelletColors[i] = Color((int)colors[COLOR_DOT + i]);
}

// "#rrggbb"
bool MazeFile::ReadColor(const std::string &text, unsigned int &color)
{
    if (text.size() != 7 || text[0] != '#' || text.find_first_not_of("0123456789abcdefABCDEF", 1) != std::string::npos)
        return false;
    color = 0xff000000u | (unsigned int)strtoul(text.c_str() + 1, nullptr, 16);
    return true;
}

// ---------------------------------------------------------------- the maze's plan

typedef std::vector<std::string> Rows;      // all of the same length

static int GetColumns(const Rows &rows)
{
    return (int)rows[0].size();
}

static std::string At(int x, int y)
{
    return "row " + std::to_string(y + 1) + ", column " + std::to_string(x + 1);
}

static bool IsRoad(char character)
{
    for (const char *road = ROAD_CHARACTERS; *road != 0; road++) {
        if (character == *road)
            return true;
    }
    return false;
}

// what is outside of the plan is neither road nor wall
static char GetCell(const Rows &rows, int x, int y)
{
    return 0 <= x && x < GetColumns(rows) && 0 <= y && y < (int)rows.size() ? rows[(size_t)y][(size_t)x] : BORDER;
}

// the left half of the nest's door, and whether the nest is whole, with a road all around it
static bool FindNest(const Rows &rows, int &doorX, int &doorY, std::string &error)
{
    int doors = 0;
    int cells = 0;
    for (int y = 0; y < (int)rows.size(); y++) {
        for (int x = 0; x < GetColumns(rows); x++) {
            char cell = rows[(size_t)y][(size_t)x];
            cells += cell == NEST || cell == DOOR ? 1 : 0;
            if (cell != DOOR)
                continue;
            if (doors++ == 0) {
                doorX = x;
                doorY = y;
            }
        }
    }
    int left = doorX - NEST_LEFT_OF_DOOR;
    bool whole = doors == 2 && cells == NEST_WIDTH * NEST_HEIGHT && GetCell(rows, doorX + 1, doorY) == DOOR;
    for (int y = 0; whole && y < NEST_HEIGHT; y++) {
        for (int x = 0; x < NEST_WIDTH; x++) {
            char cell = GetCell(rows, left + x, doorY + y);
            whole = whole && (cell == NEST || cell == DOOR);
        }
    }
    if (!whole) {
        error = "the monsters' nest has to be there once, 8 wide and 5 high: ===--=== and four rows of ======== below it";
        return false;
    }
    for (int y = -1; y <= NEST_HEIGHT; y++) {
        for (int x = -1; x <= NEST_WIDTH; x++) {
            bool inside = 0 <= x && x < NEST_WIDTH && 0 <= y && y < NEST_HEIGHT;
            if (!inside && !IsRoad(GetCell(rows, left + x, doorY + y))) {
                error = At(left + x, doorY + y) + ": there has to be a road all around the monsters' nest";
                return false;
            }
        }
    }
    return true;
}

// The tile of a wall, from what is around it: a side that is next to a road has a line, and so has a corner that is. (It gives the
// same tiles as all of the game's own mazes have. A script's walls can also be thin, which these pictures are not made for.)
static int GetWallTile(const Rows &rows, int x, int y, std::string &error, bool strict = true)
{
    char self = GetCell(rows, x, y);
    auto road = [&](int dx, int dy) { return IsRoad(GetCell(rows, x + dx, y + dy)); };
    auto wall = [&](int dx, int dy) { return GetCell(rows, x + dx, y + dy) == WALL; };
    bool up = road(0, -1), down = road(0, 1), left = road(-1, 0), right = road(1, 0);
    bool upLeft = road(-1, -1), upRight = road(1, -1), downLeft = road(-1, 1), downRight = road(1, 1);
    if (strict && ((up && down) || (left && right))) {
        error = At(x, y) + ": a wall has to be at least two cells thick";
        return -1;
    }
    if (self == WALL) {
        if (up)
            return left ? 25 : right ? 26 : 30;
        if (down)
            return left ? 27 : right ? 28 : 29;
        return left ? 31 : right ? 32 : downRight ? 33 : downLeft ? 34 : upRight ? 35 : upLeft ? 36 : (int)TILE_INTERIOR;
    }
    if (up)
        return left ? 5 : right ? 6 : 10;
    if (down)
        return left ? 7 : right ? 8 : 9;
    if (left || right)
        return left ? 11 : 12;
    // where a wall is joined to the border, its lines go over into the border's
    if (wall(0, 1) && (downLeft || downRight))
        return downRight ? 17 : 19;
    if (wall(0, -1) && (upLeft || upRight))
        return upRight ? 21 : 23;
    if (wall(1, 0) && (upRight || downRight))
        return downRight ? 18 : 22;
    if (wall(-1, 0) && (upLeft || downLeft))
        return downLeft ? 20 : 24;
    if (strict && (wall(0, 1) || wall(0, -1) || wall(1, 0) || wall(-1, 0))) {
        error = At(x, y) + ": a wall that is joined to the border cannot be more than two cells wide there";
        return -1;
    }
    return downRight ? 13 : downLeft ? 14 : upRight ? 15 : upLeft ? 16 : (int)TILE_EXTERIOR;
}

static bool HasDot(char cell)
{
    return cell == DOT || cell == POWER_DOT || cell == FAT_DOT || cell == FAST_DOT || cell == SLOW_DOT;
}

// a road that leaves the maze has to come in again at the other side
static bool CheckTunnels(const Rows &rows, std::string &error)
{
    for (int y = 0; y < (int)rows.size(); y++) {
        for (int x = 0; x < GetColumns(rows); x++) {
            bool side = x == 0 || x == GetColumns(rows) - 1;
            bool end = y == 0 || y == (int)rows.size() - 1;
            if ((!side && !end) || !IsRoad(GetCell(rows, x, y)))
                continue;
            if (side && end) {
                error = At(x, y) + ": a tunnel cannot be in a corner";
                return false;
            }
            int otherX = side ? GetColumns(rows) - 1 - x : x;
            int otherY = end ? (int)rows.size() - 1 - y : y;
            if (!IsRoad(GetCell(rows, otherX, otherY))) {
                error = At(x, y) + ": the tunnel has no other end; there has to be a road at " + At(otherX, otherY) + " too";
                return false;
            }
        }
    }
    return true;
}

// there are dots, and she can get to all of them
static bool CheckDots(const Rows &rows, int startX, int startY, std::string &error)
{
    std::vector<std::vector<bool>> reached(rows.size(), std::vector<bool>(rows[0].size(), false));
    std::vector<std::pair<int, int>> next(1, { startX, startY });
    reached[(size_t)startY][(size_t)startX] = true;
    for (size_t i = 0; i < next.size(); i++) {
        static const int steps[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
        for (const int *step : steps) {
            int x = (next[i].first + step[0] + GetColumns(rows)) % GetColumns(rows);
            int y = (next[i].second + step[1] + (int)rows.size()) % (int)rows.size();
            if (reached[(size_t)y][(size_t)x] || !IsRoad(GetCell(rows, x, y)))
                continue;
            reached[(size_t)y][(size_t)x] = true;
            next.push_back({ x, y });
        }
    }
    int dots = 0;
    for (int y = 0; y < (int)rows.size(); y++) {
        for (int x = 0; x < GetColumns(rows); x++) {
            if (!HasDot(GetCell(rows, x, y)))
                continue;
            dots++;
            if (!reached[(size_t)y][(size_t)x]) {
                error = At(x, y) + ": there is no way from Ms. Pac-Man's place to this dot";
                return false;
            }
        }
    }
    if (dots == 0)
        error = "the maze has no dots";
    return dots != 0;
}

// ---------------------------------------------------------------- reading

int MazeFile::GetLine(const char *text, const char *position)
{
    int line = 1;
    for (; text < position && *text != 0; text++)
        line += *text == '\n' ? 1 : 0;
    return line;
}

static bool ReadRows(const JSONValue &root, Rows &rows, std::string &error)
{
    const JSONValue *list = root.GetItem("maze");
    if (list == nullptr || list->m_eType != JSONValue::TYPE_ARRAY) {
        error = "there is no \"maze\", the list of its rows";
        return false;
    }
    if (list->m_Items.size() < MazeFile::ROWS || CGameSettings::MOST_ROWS < list->m_Items.size()) {
        error = "the maze has " + std::to_string(list->m_Items.size()) + " rows, but it has to have from 31 to 93";
        return false;
    }
    static const std::string known = std::string(ROAD_CHARACTERS) + (char)BORDER + (char)WALL + (char)NEST + (char)DOOR;
    for (const auto &item : list->m_Items) {
        const std::string &row = item.second.m_sString;
        rows.push_back(row);
        std::string has = "row " + std::to_string(rows.size()) + " has " + std::to_string(row.size()) + " characters, but ";
        if (rows.size() == 1 && (row.size() < MazeFile::COLUMNS || CGameSettings::MOST_COLUMNS < row.size())) {
            error = has + "it has to have from 28 to 84";
            return false;
        }
        if (row.size() != rows[0].size()) {
            error = has + "the first one has " + std::to_string(rows[0].size());
            return false;
        }
        size_t unknown = row.find_first_not_of(known);
        if (unknown != std::string::npos) {
            error = At((int)unknown, (int)rows.size() - 1) + ": '" + row[unknown] + "' means nothing";
            return false;
        }
    }
    return true;
}

// a character's place, or a text's, between a cell and the one at its right
static CellObject MakePlace(int type, int text)
{
    CellObject object(type);
    object.m_eSubposition = CellObject::CENTER_RIGHT;
    object.m_eText = text;
    return object;
}

bool MazeFile::Read(const std::string &text, Maze &maze, std::string &error)
{
    JSONValue root;
    const char *end = nullptr;
    if (!JSONValue::Parse(text.c_str(), root, &end) || root.m_eType != JSONValue::TYPE_OBJECT) {
        error = "it is not proper JSON; see around line " + std::to_string(GetLine(text.c_str(), end));
        return false;
    }
    unsigned int colors[COLORS];
    const JSONValue *list = root.GetItem("colors");
    for (int i = 0; i < COLORS; i++) {
        colors[i] = COLOR_NAMES[i].missing;
        std::string value = list != nullptr ? list->GetString(COLOR_NAMES[i].name, "") : "";
        if (!value.empty() && !ReadColor(value, colors[i])) {
            error = std::string("the color \"") + COLOR_NAMES[i].name + "\" has to be like \"#ffb897\"";
            return false;
        }
    }
    int monsters = root.GetInt("monsters", 4);
    if (monsters < 0 || 4 < monsters) {
        error = "\"monsters\" has to be from 0 to 4";
        return false;
    }
    Rows rows;
    int doorX = 0, doorY = 0;
    if (!ReadRows(root, rows, error) || !FindNest(rows, doorX, doorY, error) || !CheckTunnels(rows, error))
        return false;

    int columns = GetColumns(rows);
    maze = Maze();
    maze.m_nWidth = columns;
    maze.m_nHeight = (int)rows.size();
    maze.m_nGhosts = monsters;
    SetColors(maze, colors);
    for (size_t i = 0; i < sizeof(TILES) / sizeof(TILES[0]); i++) {
        Tileset::Tile tile;
        tile.m_nCode = (int)i;
        tile.m_nAnimation = -1;
        tile.m_sName = String(TILES[i].name);
        tile.m_sAnimation = String(TILES[i].animation);
        maze.m_Tileset.m_Tiles.push_back(tile);
    }
    maze.m_Cells.assign(rows.size(), std::vector<Cell>((size_t)columns, Cell()));
    int starts = 0, startX = 0, startY = 0;
    int nestLeft = doorX - NEST_LEFT_OF_DOOR;
    for (int y = 0; y < (int)rows.size(); y++) {
        for (int x = 0; x < columns; x++) {
            Cell &cell = maze.m_Cells[(size_t)y][(size_t)x];
            char character = GetCell(rows, x, y);
            bool nearNest = nestLeft - 1 <= x && x <= nestLeft + NEST_WIDTH && doorY - 1 <= y && y <= doorY + NEST_HEIGHT;
            if (character == NEST || character == DOOR) {
                cell.m_nTile = NEST_TILES[y - doorY][x - nestLeft];
                continue;
            }
            if (!IsRoad(character)) {
                cell.m_nTile = GetWallTile(rows, x, y, error);
                if (cell.m_nTile == -1)
                    return false;
                continue;
            }
            cell.m_nTile = nearNest ? TILE_NEST_ROAD : TILE_ROAD;
            if (HasDot(character)) {
                int type = character == POWER_DOT ? CellObject::POWER_PELLET : character == FAT_DOT ? CellObject::FAT_PELLET :
                           character == FAST_DOT ? CellObject::FAST_PELLET : CellObject::PELLET;
                cell.m_Objects.push_back(CellObject(type));
            }
            if (character == SLOW_ROAD || character == SLOW_DOT)
                cell.m_Objects.push_back(CellObject(CellObject::SLOWDOWN));
            if (character == START) {
                cell.m_Objects.push_back(MakePlace(CellObject::PACMAN, 6));
                starts++;
                startX = x;
                startY = y;
            }
        }
    }
    if (starts != 1 || !IsRoad(GetCell(rows, startX + 1, startY))) {
        error = "there has to be one P, where Ms. Pac-Man starts, with a road at its right";
        return false;
    }
    enum { TEXT_READY = 1, TEXT_PLAYER_ONE = 2, NO_TEXT = 6 };
    std::vector<CellObject> &above = maze.m_Cells[(size_t)doorY - 1][(size_t)doorX].m_Objects;
    above.push_back(MakePlace(CellObject::GHOST_BLINKY, NO_TEXT));
    above.push_back(MakePlace(CellObject::TEXT, TEXT_PLAYER_ONE));
    maze.m_Cells[(size_t)(doorY + NEST_HEIGHT)][(size_t)doorX].m_Objects.push_back(MakePlace(CellObject::TEXT, TEXT_READY));
    return CheckDots(rows, startX, startY, error);
}

// ---------------------------------------------------------------- writing

static char GetCharacter(const Cell &cell, bool &startAtRight)
{
    int tile = cell.m_nTile;
    if (tile != TILE_ROAD && tile != TILE_NEST_ROAD)
        return tile == 47 ? DOOR : 37 <= tile ? NEST : tile == TILE_EXTERIOR || (5 <= tile && tile <= 24) ? BORDER : WALL;
    char character = ROAD;
    bool slow = false;
    for (const CellObject &object : cell.m_Objects) {
        switch (object.m_eType) {
        case CellObject::PELLET: character = DOT; break;
        case CellObject::POWER_PELLET: character = POWER_DOT; break;
        case CellObject::FAT_PELLET: character = FAT_DOT; break;
        case CellObject::FAST_PELLET: character = FAST_DOT; break;
        case CellObject::SLOWDOWN: slow = true; break;
        case CellObject::PACMAN: startAtRight = object.m_eSubposition == CellObject::CENTER_RIGHT; return START;
        }
    }
    return slow && character == ROAD ? (char)SLOW_ROAD : slow && character == DOT ? (char)SLOW_DOT : character;
}

// SetColors the other way round
static void GetColors(const Maze &maze, unsigned int colors[COLORS])
{
    auto replacement = [&maze](MazeBlinkPhase phase, unsigned int original) {
        for (const Tileset::ReplacePair &pair : maze.m_Tileset.m_Colors[phase]) {
            if (pair.m_Original.GetARGB() == original)
                return pair.m_Replacement.GetARGB();
        }
        return original;
    };
    colors[COLOR_WALL] = replacement(MAZE_NORMAL, 0xff00ff00);
    colors[COLOR_LINE] = replacement(MAZE_NORMAL, 0xff0000ff);
    colors[COLOR_DOOR] = replacement(MAZE_NORMAL, 0xffffffff);
    colors[COLOR_FLASH] = replacement(MAZE_BLINK, 0xff0000ff);
    for (int i = 0; i < 4; i++)
        colors[COLOR_DOT + i] = maze.m_PelletColors[i].GetARGB();
}

std::string MazeFile::Write(const Maze &maze)
{
    unsigned int colors[COLORS];
    GetColors(maze, colors);
    std::string text = "{\n  \"colors\": {\n";
    for (int i = 0; i < COLORS; i++) {
        char line[64];
        snprintf(line, sizeof(line), "    \"%s\": \"#%06x\"%s\n", COLOR_NAMES[i].name, colors[i] & 0xffffff, i == COLORS - 1 ? "" : ",");
        text += line;
    }
    text += "  },\n  \"monsters\": " + std::to_string(maze.m_nGhosts) + ",\n  \"maze\": [\n";
    for (size_t y = 0; y < maze.m_Cells.size(); y++) {
        std::string row;
        for (const Cell &cell : maze.m_Cells[y]) {
            bool startAtRight = true;
            row += GetCharacter(cell, startAtRight);
            if (!startAtRight && 1 < row.size())    // she is at the left of this cell: the same place as at the right of the last one
                row.replace(row.size() - 2, 2, "P ");
        }
        text += "    \"" + row + (y + 1 == maze.m_Cells.size() ? "\"\n" : "\",\n");
    }
    return text + "  ]\n}\n";
}

// ---------------------------------------------------------------- for scripts

bool MazeFile::SetWall(Maze &maze, int x, int y, bool wall)
{
    Rows rows;
    for (const std::vector<Cell> &cells : maze.m_Cells) {
        std::string row;
        bool startAtRight;
        for (const Cell &cell : cells)
            row += GetCharacter(cell, startAtRight);
        rows.push_back(row);
    }
    int tile = maze.m_Cells[(size_t)y][(size_t)x].m_nTile;
    bool edge = x == 0 || y == 0 || x == GetColumns(rows) - 1 || y == (int)rows.size() - 1;
    if (edge || TILE_NEST_TOP_LEFT <= tile)     // the nest and the road around it, too
        return false;
    rows[(size_t)y][(size_t)x] = (char)(wall ? WALL : ROAD);
    maze.m_Cells[(size_t)y][(size_t)x].m_nTile = TILE_ROAD;
    if (wall)
        maze.m_Cells[(size_t)y][(size_t)x].m_Objects.clear();
    std::string error;
    for (int nearY = y - 1; nearY <= y + 1; nearY++) {
        for (int nearX = x - 1; nearX <= x + 1; nearX++) {
            char cell = GetCell(rows, nearX, nearY);
            if (cell == WALL || cell == BORDER)
                maze.m_Cells[(size_t)nearY][(size_t)nearX].m_nTile = GetWallTile(rows, nearX, nearY, error, false);
        }
    }
    return true;
}

bool MazeFile::SetColor(Maze &maze, const char *name, unsigned int color)
{
    unsigned int colors[COLORS];
    GetColors(maze, colors);
    for (int i = 0; i < COLORS; i++) {
        if (std::string(COLOR_NAMES[i].name) == name) {
            colors[i] = color;
            SetColors(maze, colors);
            return true;
        }
    }
    return false;
}
