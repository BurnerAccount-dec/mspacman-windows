// TouchOutputEvent, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/System/Input/TouchOutputEvent.h"

// 0x2c1cdc
TouchOutputEvent::TouchOutputEvent()
{
    m_iX = 0;
    m_iY = 0;
    m_iLastX = 0;
    m_iLastY = 0;
    m_iField8 = 0;
    m_iFieldA = 0;
    m_eType = 0;
    m_iFieldE = 1;
    m_iIndex = 0;
}

// 0x2c1d08: the position and the last position
void TouchOutputEvent::Offset(short dx, short dy)
{
    m_iLastX = (short)(dx + m_iLastX);
    m_iX = (short)(dx + m_iX);
    m_iY = (short)(dy + m_iY);
    m_iLastY = (short)(dy + m_iLastY);
}
