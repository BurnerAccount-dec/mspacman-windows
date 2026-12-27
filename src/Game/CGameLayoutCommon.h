// CGameLayoutCommon (libfmk.so, arm64): what is around the maze while a game goes on: the pause button, the number of the
// stage, and the joystick or a hint how to swipe.
#pragma once
#include "NamcoWorksApi/Types/Rect.h"

class CMaze;
namespace NamcoWorks { namespace System {
namespace Importers { class ImageData; namespace Momonga { class MomongaSprite; } }
namespace Rendering { class Renderer; }
} }

class CGameLayoutCommon
{
public:
    typedef NamcoWorksApi::Types::nwRectT<int> Rect;

    bool m_bPausePressed;       // 0x00: the pause button is held down
    Rect m_PauseButton;         // 0x04
    int m_nStageX;              // 0x0c: the number of the stage's left top corner
    int m_nStageY;              // 0x10
    Rect m_Joystick;            // 0x14
    Rect m_SwipeText;           // 0x1c
    Rect m_SwipeArrows[2];      // 0x44, or 0x34 and 0x3c: the room for them; the second is only for a wide page
    int m_nBelowFruit;          // the bottom of the big fruit in a wide page, or 0
    Rect m_BigFruit;            // new: the same, or nothing
    float m_fArrowMove;         // 0x80: 0 to 1, of the way to the next one's place
    static bool m_bArrowsFade;  // new: a script can make them stay
    float m_fArrowTime;         // 0x8c: how long they have been there

    CGameLayoutCommon();
    void InitGameLayoutCommon();
    void Update(int ticks);
    bool ButtonPressed(float x, float y, int phase);
    int GetDPadTouch(float x, float y);
    void DrawMenuButton();
    void DrawController(NamcoWorks::System::Rendering::Renderer *renderer);
    void DrawStageNumber();
    bool FindRoom(float width, float height, Rect &room);

private:
    NamcoWorks::System::Importers::Momonga::MomongaSprite *m_pPauseSprite;      // CBridge's 0x108
    NamcoWorks::System::Importers::Momonga::MomongaSprite *m_pJoystickSprite;   // CBridge's 0x100
    int m_nPauseFrame;          // CBridge's 0x1b4
    int m_nLastWidth;           // new: the page's, when the places were found
    int m_nLastHeight;
    int m_nPausePressedFrame;   // CBridge's 0x1b6

    static int GetArrowSize();
    Rect GetArrowPlace(const Rect &room);
    void ComputeMenuButtonZone();
    void ComputeStageNumberPosition();
    void ComputeJoystickZone();
    void ComputeSwipeTextBorders();
    void ComputeSwipeArrowsMaxBorders();
    void DrawControllerJoystick(NamcoWorks::System::Rendering::Renderer *renderer);
    void DrawControllerSwipe(NamcoWorks::System::Rendering::Renderer *renderer);
    void DrawImage(NamcoWorks::System::Rendering::Renderer *renderer, int resource, const Rect &place, float angle, float alpha);
};
