// TouchOutputEvent (libfmk.so, arm64): a touch as the user interface gets it, in the widget's coordinates while it is
// passed down the tree. The game names it outside any namespace.
#pragma once

class TouchOutputEvent
{
public:
    short m_iX;         // 0x00
    short m_iY;         // 0x02
    short m_iLastX;     // 0x04: where the touch was before
    short m_iLastY;     // 0x06
    short m_iField8;    // 0x08: not read by the code rewritten so far
    short m_iFieldA;    // 0x0a: not read by the code rewritten so far
    short m_eType;      // 0x0c: 0 down; 2 move; 11 held; 12 dragged, 13 flicked, 14 stopped, 15 let go (scrolling)
    short m_iFieldE;    // 0x0e: 1; not read by the code rewritten so far
    short m_iIndex;     // 0x10: the finger

    TouchOutputEvent();
    void Offset(short dx, short dy);
};
