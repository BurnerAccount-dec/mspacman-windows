// New, not in the game: the table "game" of the scripts. docs/MODDING.md describes its functions.
#pragma once

struct lua_State;

namespace GameLibrary
{
    void Open(lua_State *state);        // makes the table
    void Forget();                      // the pictures and sounds that scripts used, for a new game

    // names in scripts, and places: a column and a row from 1, as in a maze's file, while the game's map is turned
    extern const char *const DIRECTIONS[5];     // by CStageData's DIRECTION_, with a null at the end
    extern const char *const MONSTERS[5];       // by CGhostAI's numbers
    int GetColumn(int tileX);
    int GetRow(int tileY);
    const char *GetCellName(int tile);
    const char *GetFruitName(int fruit);
}
