// Maze, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "Game/Maze.h"
#include "Game/CProgressData.h"
#include "Game/PacManTEWindow.h"
#include "NamcoWorks/System/IO/FileDescriptor.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorks/System/Resources/ResourceData.h"
#include "NamcoWorks/System/Resources/ResourceItem.h"
#include "NamcoWorks/System/Resources/ResourceManager.h"
#include "NamcoWorksApi/Split.h"
#include "Platform/Log.h"
#include "tinyxml.h"
#include <cstdlib>
#include <cstring>

using NamcoWorks::System::Importers::Momonga::MomongaSprite;
using NamcoWorks::System::Rendering::Renderer;
using NamcoWorks::System::Resources::ResourceItem;
using NamcoWorks::System::Resources::ResourceManager;
using NamcoWorksApi::Types::Array;
using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;

// ---------------------------------------------------------------- Tileset

// 0x2c2ee4
Tileset::Tileset() : m_nTileSize(17), m_pSprite(nullptr)
{
}

// 0x36be60: the sprite for the window's size, and the tiles' places in it. (The packs' mazes can have smoother tiles.)
void Tileset::Decorate()
{
    CProgressData *progress = CProgressData::GetInstance();
    m_pSprite = PacManTEWindow::GetInstance()->GetPooledSprite(
        progress->m_bSmoothTiles ? ResourcesPool::SPRITE_MAZE_SMOOTH : ResourcesPool::SPRITE_MAZE);
    for (Tile &tile : m_Tiles)
        tile.m_nAnimation = m_pSprite->GetAnimationByName(tile.m_sAnimation.c_str());
    m_nTileSize = m_pSprite->GetFrameWidth(0);
}

// ---------------------------------------------------------------- CellObject

// 0x2c2d5c
CellObject::CellObject(int type)
    : m_eType(type), m_eStartDirection(LEFT), m_eDirection(LEFT), m_eSubposition(CENTER), m_eText(6), m_nPairX(-1), m_nPairY(-1),
      m_nTrigger(-1)
{
}

// ---------------------------------------------------------------- reading the file

// no function of its own in the game: the word's number in the list, or the one for words that are not there
static int FindWord(const char *word, const char *const *words, int count, int missing)
{
    for (int i = 0; i < count; i++) {
        if (word != nullptr && strcmp(word, words[i]) == 0)
            return i;
    }
    return missing;
}

// 0x326f18
static int ParseCellObjectType(const char *name)
{
    static const char *const names[] = {
        "PELLET", "POWER_PELLET", "FAT_PELLET", "FAST_PELLET", "PACMAN", "FRUIT", "DOOR", "NO_TURN", "SLOWDOWN", "SPEEDUP",
        "TEXT", "GHOST_BLINKY", "GHOST_PINKY", "GHOST_INKY", "GHOST_CLYDE", "NO_TURN_STRAIGHT", "BONUS_FRUIT", "TRIGGER",
    };
    return FindWord(name, names, 18, CellObject::PELLET);
}

// 0x32719c
static int ParseCellObjectSubposition(const char *name)
{
    static const char *const names[] = {
        "TOP_LEFT", "TOP_RIGHT", "BOTTOM_LEFT", "BOTTOM_RIGHT", "CENTER_TOP", "CENTER_BOTTOM", "CENTER_LEFT", "CENTER_RIGHT",
    };
    return FindWord(name, names, 8, CellObject::CENTER);
}

// 0x32730c
static int ParseStartDirection(const char *name)
{
    static const char *const names[] = { "LEFT", "RIGHT", "UP", "DOWN" };
    return FindWord(name, names, 4, CellObject::LEFT);
}

// 0x3273f8
static int ParseText(const char *name)
{
    static const char *const names[] = { "CONGRATULATIONS", "READY", "PLAYER_ONE" };
    return FindWord(name, names, 3, 6);
}

// 0x3274cc
static int ParseTrigger(const char *name)
{
    static const char *const names[] = {
        "TRIGGER_00", "TRIGGER_01", "TRIGGER_02", "TRIGGER_03", "TRIGGER_04",
        "TRIGGER_05", "TRIGGER_06", "TRIGGER_07", "TRIGGER_08", "TRIGGER_09",
    };
    return FindWord(name, names, 10, -1);
}

// 0x382374: what only some objects have
static void FillCellObjectSpecific(CellObject &object, TiXmlElement *element)
{
    switch (object.m_eType) {
    case CellObject::PACMAN:
    case CellObject::GHOST_BLINKY:
        object.m_eStartDirection = ParseStartDirection(element->Attribute("startdirection"));
        object.m_eSubposition = ParseCellObjectSubposition(element->Attribute("subposition"));
        break;
    case CellObject::FRUIT:
    case CellObject::GHOST_PINKY:
    case CellObject::GHOST_INKY:
    case CellObject::GHOST_CLYDE:
        object.m_eSubposition = ParseCellObjectSubposition(element->Attribute("subposition"));
        break;
    case CellObject::DOOR: {
        Array<String> pair;
        NamcoWorksApi::Split(String(element->Attribute("pair")), ",", pair);
        if (pair.Count() == 2) {
            object.m_nPairX = pair[0].ToInt();
            object.m_nPairY = pair[1].ToInt();
        }
        break;
    }
    case CellObject::NO_TURN:
        object.m_eDirection = ParseStartDirection(element->Attribute("direction"));
        break;
    case CellObject::TEXT:
        object.m_eSubposition = ParseCellObjectSubposition(element->Attribute("subposition"));
        object.m_eText = ParseText(element->Attribute("text"));
        break;
    case CellObject::TRIGGER:
        object.m_nTrigger = ParseTrigger(element->Attribute("text"));
        break;
    }
}

// no function of its own in the game: an element's whole number, or colour
static int GetNumber(TiXmlElement *element, const char *name, int base)
{
    const char *text = element->Attribute(name);
    return text != nullptr ? (int)strtoul(text, nullptr, base) : 0;
}

// 0x4300ec, with Init (0x3a25ac)
Maze::Maze() : m_nHeight(28), m_nWidth(31), m_nGhosts(4)
{
    for (Color &color : m_PelletColors)
        color = Color::WHITE;
}

// 0x43062c (LoadXML). (The packs' mazes can be read without their objects, for their pictures, and from packed files.)
bool Maze::Load(const String &fileName)
{
    ResourceManager *resources = ResourceManager::m_pKernelModuleInst;
    if (resources == nullptr)
        return false;
    NamcoWorks::System::IO::FileDescriptor file(fileName, NamcoWorks::System::IO::FILE_TYPE_RAW);
    ResourceItem *item = resources->GetResource(file);
    if (item == nullptr || item->m_pData == nullptr) {
        _nwKrnOutPrintfI("File \"%s\" not found\n", fileName.c_str());
        return false;
    }
    std::vector<char> text((char *)item->m_pData->m_pData, (char *)item->m_pData->m_pData + item->m_pData->m_nDataSize);
    text.push_back(0);
    TiXmlDocument document;
    document.Parse(text.data(), nullptr, TIXML_ENCODING_UNKNOWN);
    if (document.Error() || document.FirstChildElement() == nullptr)
        return false;
    for (TiXmlElement *element = document.FirstChildElement()->FirstChildElement(); element != nullptr;
         element = element->NextSiblingElement()) {
        const char *name = element->Value();
        String value(element->GetText());
        if (strcmp(name, "width") == 0)
            m_nWidth = value.ToInt();
        else if (strcmp(name, "height") == 0)
            m_nHeight = value.ToInt();
        else if (strcmp(name, "ghosts") == 0)
            m_nGhosts = value.ToInt();
        else if (strcmp(name, "pattern") == 0)
            m_sPattern = value;
        else if (strcmp(name, "tilemap") == 0)
            LoadTiles(element);
        else if (strcmp(name, "grid") == 0)
            LoadGrid(element);
        else if (strcmp(name, "objectlist") == 0)
            LoadObjects(element);
        else if (strcmp(name, "colors") == 0)
            LoadColors(element);
        else if (strcmp(name, "colorpellets") == 0)
            LoadPelletColors(element);
    }
    return true;
}

void Maze::LoadTiles(TiXmlElement *tiles)
{
    for (TiXmlElement *element = tiles->FirstChildElement(); element != nullptr; element = element->NextSiblingElement()) {
        Tileset::Tile tile;
        tile.m_nCode = GetNumber(element, "code", 10);
        tile.m_nAnimation = -1;
        tile.m_sName = String(element->Attribute("tile"));
        tile.m_sAnimation = String(element->Attribute("anim"));
        m_Tileset.m_Tiles.push_back(tile);
    }
}

void Maze::LoadColors(TiXmlElement *phases)
{
    for (TiXmlElement *phase = phases->FirstChildElement(); phase != nullptr; phase = phase->NextSiblingElement()) {
        String value(phase->Attribute("value"));
        if (!value.EqualsNC("normal") && !value.EqualsNC("blink"))
            continue;
        std::vector<Tileset::ReplacePair> &colors = m_Tileset.m_Colors[value.EqualsNC("blink") ? MAZE_BLINK : MAZE_NORMAL];
        colors.clear();
        for (TiXmlElement *color = phase->FirstChildElement(); color != nullptr; color = color->NextSiblingElement()) {
            Tileset::ReplacePair pair = { Color(GetNumber(color, "original", 16)), Color(GetNumber(color, "replacement", 16)) };
            colors.push_back(pair);
        }
    }
}

void Maze::LoadPelletColors(TiXmlElement *pellets)
{
    static const char *const names[] = { "PELLET", "POWER_PELLET", "FAT_PELLET", "FAST_PELLET" };
    for (TiXmlElement *pellet = pellets->FirstChildElement(); pellet != nullptr; pellet = pellet->NextSiblingElement()) {
        int type = FindWord(pellet->Attribute("name"), names, 4, -1);
        if (type != -1)
            m_PelletColors[type] = Color(GetNumber(pellet, "color", 16));
    }
}

void Maze::LoadGrid(TiXmlElement *rows)
{
    m_Cells.assign((size_t)m_nHeight, std::vector<Cell>((size_t)m_nWidth, Cell()));
    size_t y = 0;
    for (TiXmlElement *row = rows->FirstChildElement(); row != nullptr && y < m_Cells.size(); row = row->NextSiblingElement(), y++) {
        Array<String> tiles;
        NamcoWorksApi::Split(String(row->GetText()), " ", tiles);
        for (int x = 0; x < tiles.Count() && x < m_nWidth; x++)
            m_Cells[y][(size_t)x].m_nTile = tiles[x].ToInt();
    }
}

// objects that are all alike are given as a list of their places, "x,y;x,y;"
void Maze::LoadObjects(TiXmlElement *types)
{
    for (TiXmlElement *element = types->FirstChildElement(); element != nullptr; element = element->NextSiblingElement()) {
        int type = ParseCellObjectType(element->Attribute("name"));
        if (element->Attribute("list") != nullptr) {
            Array<String> places;
            NamcoWorksApi::Split(String(element->Attribute("list")), ";,", places);
            for (int i = 0; i + 1 < places.Count(); i += 2)
                AddObject(places[i].ToInt(), places[i + 1].ToInt(), CellObject(type));
            continue;
        }
        for (TiXmlElement *place = element->FirstChildElement(); place != nullptr; place = place->NextSiblingElement()) {
            CellObject object(type);
            FillCellObjectSpecific(object, place);
            AddObject(GetNumber(place, "x", 10), GetNumber(place, "y", 10), object);
        }
    }
}

void Maze::AddObject(int x, int y, const CellObject &object)
{
    if (0 <= y && y < (int)m_Cells.size() && 0 <= x && x < (int)m_Cells[(size_t)y].size())
        m_Cells[(size_t)y][(size_t)x].m_Objects.push_back(object);
}

// ---------------------------------------------------------------- its picture

// 0x36bf20
void Maze::Decorate()
{
    m_Tileset.Decorate();
}

// 0x40dd74: every tile but the door of the ghosts' nest, which opens. (The game can also draw a small plan of it, for the
// lists of mazes. New: of a large maze only this part, in pixels.)
void Maze::Render(Renderer *renderer, int left, int top, int width, int height)
{
    MomongaSprite *sprite = m_Tileset.m_pSprite;
    int size = m_Tileset.m_nTileSize;
    for (size_t y = 0; y < m_Cells.size(); y++) {
        for (size_t x = 0; x < m_Cells[y].size(); x++) {
            const Tileset::Tile &tile = m_Tileset.m_Tiles[(size_t)m_Cells[y][x].m_nTile];
            int placeX = (int)x * size - left;
            int placeY = (int)y * size - top;
            bool seen = width == 0 || (-size < placeX && placeX < width && -size < placeY && placeY < height);
            if (!seen || tile.m_sAnimation == "nest_door")
                continue;
            int frame = sprite->GetAnimFrameFromTick(tile.m_nAnimation, 0);
            sprite->PaintAnimFrame(tile.m_nAnimation, frame, placeX, placeY, 0);
        }
    }
    renderer->Fence();
}
