// The game's resource pool (libfmk.so, arm64): the files the game asks for by number. The list is
// generic/resourcesPoolConfiguration.rpxml; a resource there has a file for each of several screen sizes, some of
// them for one language only, and the pool picks the largest set the window has room for.
#pragma once
#include "NamcoWorksApi/Types/Array.h"
#include "NamcoWorksApi/Types/String.h"

namespace NamcoWorks { namespace System {
namespace Importers { class Font; }
namespace Resources { class ResourceItem; }
} }

enum POOLED_RESOURCE_TYPES {
    POOLED_DEFAULT = 0,
    POOLED_SOUND = 1,           // not loaded by the pool
    POOLED_FONT = 2,
    POOLED_CUSTOM_SIZE = 3,     // its size is chosen by the code that uses it
    POOLED_INGAME_SIZE = 4      // sized for the maze, which leaves room for the score
};

// one file of a resource (0x70 bytes)
class PoolSpecificResource
{
public:
    NamcoWorksApi::Types::String m_sFileName;   // 0x00
    int m_nMinWidth;                            // 0x30: the window's shorter side
    int m_nMinHeight;                           // 0x34: its longer side
    NamcoWorksApi::Types::String m_sLanguage;   // 0x38: "" for every language
    int m_eType;                                // 0x68: POOLED_RESOURCE_TYPES, as its resource

    PoolSpecificResource(NamcoWorksApi::Types::String fileName, int minWidth, int minHeight,
                         NamcoWorksApi::Types::String &language, POOLED_RESOURCE_TYPES type);
    static int ResolutionCompareFunc(PoolSpecificResource *&first, PoolSpecificResource *&second);
};

// a resource (0x70 bytes)
class PoolResource
{
public:
    NamcoWorksApi::Types::Array<PoolSpecificResource *> m_Specific;     // 0x00: by language, then from the smallest
    int m_nSelected;                                                    // 0x30: -1 until one is picked
    NamcoWorksApi::Types::String m_sName;                               // 0x38
    int m_eType;                                                        // 0x68: POOLED_RESOURCE_TYPES

    PoolResource(NamcoWorksApi::Types::String name, POOLED_RESOURCE_TYPES type);
    ~PoolResource();
};

class ResourcesPool
{
public:
    // the numbers the code rewritten so far uses
    enum {
        SPRITE_MENU_BUTTON = 0,
        SPRITE_MENU_ICONS = 1,
        SPRITE_BORDERS = 2,             // the neon border of the menus
        SPRITE_BORDERS_INVERTED = 3,    // the neon border of the title page
        FONT_LARGE = 4,
        FONT_TITLE = 5,
        FONT_HELP = 6,
        FONT_SMALL = 7,
        SPRITE_GAME_TITLE = 8,
        IMAGE_BACKGROUND = 9,
        SPRITE_COFFEEBREAK = 0xa,       // the scenes between the stages
        SPRITE_FRUITS = 0xc,
        SPRITE_MAZE = 0xf,              // the tiles; the maze's sprites have a file for each size of a cell
        SPRITE_PAUSE_BUTTON = 0x10,
        SPRITE_OBJECTS = 0x11,          // the characters, numbers and texts, and the animation of InitialLoadingPage
        SPRITE_PELLETS = 0x12,
        IMAGE_ACHIEVEMENT = 0x13,
        IMAGE_START_LOGO = 0x15,        // the picture of the start page
        IMAGE_OPTIONS_LOGO = 0x17,      // the picture of the options page
        IMAGE_MENU_LOGO = 0x18,         // the cherry of the main menu
        SPRITE_SOCIAL_ICONS = 0x19,
        IMAGE_LOADING_CIRCLE = 0x1b,
        IMAGE_CONGRATULATIONS = 0x1c,   // the picture of the pages after a game
        SPRITE_ACHIEVEMENT_BORDER = 0x1d,
        SPRITE_NAMCO_TITLE = 0x2e,
        SPRITE_REG_WALL = 0x2f,         // the title page's logo
        SPRITE_ACHIEVEMENT_ICONS = 0x31,
        SPRITE_JOYSTICK = 0x35,
        IMAGE_JOYSTICK_UP = 0x36,       // what is behind the joystick
        IMAGE_JOYSTICK_RIGHT = 0x37,
        IMAGE_JOYSTICK_LEFT = 0x38,
        IMAGE_JOYSTICK_IDLE = 0x39,
        IMAGE_JOYSTICK_DOWN = 0x3a,
        IMAGE_ARROW = 0x3c,             // shows how to swipe
        SPRITE_MAZE_SMOOTH = 0x3f,
        IMAGE_TRUSTE = 0x46,
        SPRITE_TABLE_BORDER = 0x47,
        SPRITE_NAMCO_LOGO = 0x4b        // the logo of LogoPage
    };

    NamcoWorksApi::Types::Array<PoolResource *> m_Resources;                        // 0x00: by number; null for one not used
    NamcoWorksApi::Types::Array<NamcoWorks::System::Importers::Font *> m_Fonts;     // 0x30: the fonts made ready

    static NamcoWorksApi::Types::String m_sCurrentLanguage;

    ResourcesPool(NamcoWorksApi::Types::String fileName);
    ~ResourcesPool();

    int GetResourceCount();
    void SetSpecificResources(int width, int height);
    void SetCustomSizedSpecificResource(int id, int width, int height);
    void GetSpecificResourcesPath(int id, NamcoWorksApi::Types::Array<NamcoWorksApi::Types::String> &paths);
    NamcoWorksApi::Types::String GetSpecificResourceName(int id);
    NamcoWorksApi::Types::String GetSafeFontName(int id);
    NamcoWorks::System::Resources::ResourceItem *GetSpecificResource(int id, int type);
    NamcoWorks::System::Importers::Font *GetFont(int id);
    void LoadResource(int id);
    void LoadFont(int id);
    void UnloadAllResources();
    static float TTFSize(float size, int side, const float *percents);
};
