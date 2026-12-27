// New, not in the game: what scripts can do to the picture of the maze, to the time, to the keys and to how the characters look. The
// maze is drawn as always; then its picture is taken from the window and drawn again, bent, turned, copied and coloured.
#pragma once
#include <string>

namespace NamcoWorks { namespace System {
namespace Importers { class ImageData; }
namespace Rendering { class Renderer; }
} }

class Effects
{
public:
    struct View
    {
        float m_fAngle;     // degrees, clockwise
        float m_fZoom;      // 1 is the usual size
        float m_fWave;      // 0 to 1
        float m_fTwist;     // degrees at the middle, less further out
        float m_fPhase;     // where the waves and the colours are, 1 is once round
        float m_fColors;    // 0 to 1: how much of the rainbow is in it
        float m_fEcho;      // 0 to 0.95: how much of the last picture stays
        float m_fStretchX;  // 1; -1 is mirrored
        float m_fStretchY;
        int m_nCopies;      // 1 to 4 in each direction, every other one mirrored

        View();
        bool IsUsual() const;
    };

    enum { CONTROLS_NORMAL, CONTROLS_TURNED, CONTROLS_REVERSED };      // by how many quarters
    enum { PLAYER = 4, CHARACTERS = 5 };    // the monsters are 0 to 3
    enum { DOTS = CHARACTERS, FRUIT, WALLS, SCORE, LIVES, STAGES, ARROWS, PARTS };      // what else can be hidden

    static View m_View;
    static float m_fSpeed;                  // of the game
    static int m_eControls;
    static bool m_bHidden[PARTS];
    static int m_nRealTime;                 // the last frame's

    static void Reset();
    static int GetGameTime(int ticks);                          // how long a frame is for the game
    static unsigned int GetKey(unsigned int key);               // what a key means now
    static bool SetDisguise(int character, const char *as);     // null for none. False when there is no such picture
    static bool DrawDisguise(int character, int direction, int frame, int x, int y);    // false when it has none
    static bool IsHidden(int part);
    static void ShowText(const char *text, int time);
    static void Update(int ticks);
    static void Paint(NamcoWorks::System::Rendering::Renderer *renderer);

private:
    static void DrawText();
    static void DrawPicture(NamcoWorks::System::Rendering::Renderer *renderer, NamcoWorks::System::Importers::ImageData *picture, const View &view, float alpha);
    static void ForgetPictures(NamcoWorks::System::Rendering::Renderer *renderer);

    static float m_fTimeLeft;               // of a frame, less than a millisecond
    static std::string m_sDisguises[CHARACTERS];
    static std::string m_sText;
    static int m_nTextTime;
    static int m_nEchoTime;                 // since the last picture was kept
    static NamcoWorks::System::Importers::ImageData *m_pPicture;    // of this frame
    static NamcoWorks::System::Importers::ImageData *m_pLast;       // as it was shown before
    static int m_nPictureWidth, m_nPictureHeight;
    static bool m_bLastKnown;
};
