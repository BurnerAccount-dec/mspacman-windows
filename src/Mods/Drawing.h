// New, not in the game: what scripts can draw while they are asked to: texts, boxes, the game's pictures and their own. Places are
// columns and rows of the maze from 1, and can be between two; a whole number is the middle of a cell.
#pragma once
#include <string>
#include <vector>

class Drawing
{
public:
    struct Style
    {
        unsigned int m_uColor = 0xffffffff;     // with how solid it is
        bool m_bInView = false;                 // the place is one of the view, and does not scroll with the maze
        bool m_bSmall = false;                  // a text's font
        float m_fSize = 0.0f;                   // a picture's width in cells; 0 for its own
        float m_fAngle = 0.0f;                  // of a player's own picture
    };

    static void DrawText(const char *text, float x, float y, const Style &style);      // around the place
    static void DrawBox(float x, float y, float width, float height, const Style &style);      // from the corner of a cell
    static bool DrawPicture(const char *name, float x, float y, const Style &style);    // false for none with this name
    static std::vector<std::string> GetPictureNames();      // the game's
    static void Forget();                                   // the players' own

private:
    static void GetPlace(float x, float y, const Style &style, float &screenX, float &screenY);
};
