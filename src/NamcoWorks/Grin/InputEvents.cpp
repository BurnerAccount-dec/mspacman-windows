// NamcoWorks::Grin input events, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/InputEvents.h"
#include "NamcoWorks/System/Kernel/Root.h"
#include "NamcoWorksApi/Time/HighResTimer.h"

namespace NamcoWorks { namespace Grin {

using System::Events::GenericEvent;
using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;

ClassDesc *InputEvent::CD;

// 0x2b3344
ClassDesc *InputEvent::GetCD()
{
    return CD;
}

// 0x354f9c
bool InputEvent::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x354f54
bool InputEvent::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x35e828
InputEvent::~InputEvent()
{
}

ClassDesc *TouchInputEvent::CD;

// 0x2b3354
ClassDesc *TouchInputEvent::GetCD()
{
    return CD;
}

// 0x357a88
bool TouchInputEvent::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3550b0
bool TouchInputEvent::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x35e8f8
TouchInputEvent::~TouchInputEvent()
{
}

ClassDesc *KeyEvent::CD;

// 0x2b3384
ClassDesc *KeyEvent::GetCD()
{
    return CD;
}

// 0x355140
bool KeyEvent::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3550f8
bool KeyEvent::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x35e85c
KeyEvent::~KeyEvent()
{
}

ClassDesc *TrackBallEvent::CD;

// 0x2b3394
ClassDesc *TrackBallEvent::GetCD()
{
    return CD;
}

// 0x35517c
bool TrackBallEvent::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x354fd8
bool TrackBallEvent::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x35e890
TrackBallEvent::~TrackBallEvent()
{
}

ClassDesc *AccelerometerEvent::CD;

// 0x2b3374
ClassDesc *AccelerometerEvent::GetCD()
{
    return CD;
}

// 0x357a10
bool AccelerometerEvent::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x355020
bool AccelerometerEvent::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x35e8c4
AccelerometerEvent::~AccelerometerEvent()
{
}

// inlined in InstantiateClass (0x35aa28)
InputEvent::InputEvent()
{
}

// inlined in the events' constructors
InputEvent::InputEvent(void *sender, void *param1) : GenericEvent(sender, param1)
{
}

// 0x35aa28
void *InputEvent::InstantiateClass()
{
    return new InputEvent();
}

// 0x35e918
TouchInputEvent::TouchInputEvent()
{
    m_nTime = NamcoWorksApi::Time::HighResTimer::GetClockValue(false);
}

// 0x35e9b0
TouchInputEvent::TouchInputEvent(void *sender, short type, short index, short x, short y) : InputEvent(sender, nullptr)
{
    m_iType = type;
    m_iIndex = index;
    m_iX = x;
    m_iY = y;
    m_nTime = NamcoWorksApi::Time::HighResTimer::GetClockValue(false);
}

// 0x35e96c
void *TouchInputEvent::InstantiateClass()
{
    return new TouchInputEvent();
}

// inlined in InstantiateClass (0x35ab4c)
KeyEvent::KeyEvent()
{
    m_iCharacter = 0;
}

// inlined in SendKeyFromVirtualKeyboard (0x35b1c8)
KeyEvent::KeyEvent(int key, int character, bool pressed) : InputEvent(nullptr, nullptr)
{
    m_iKey = key;
    m_iCharacter = character;
    m_bPressed = pressed;
}

// 0x35ab4c
void *KeyEvent::InstantiateClass()
{
    return new KeyEvent();
}

// inlined in InstantiateClass (0x35aba4)
TrackBallEvent::TrackBallEvent()
{
    m_bPressed = false;
}

// inlined in SendTrackBallEvent (0x35b284)
TrackBallEvent::TrackBallEvent(float x, float y, bool pressed) : InputEvent(nullptr, nullptr)
{
    m_bPressed = pressed;
    m_fX = x;
    m_fY = y;
}

// 0x35aba4
void *TrackBallEvent::InstantiateClass()
{
    return new TrackBallEvent();
}

// 0x35a9b8
AccelerometerEvent::AccelerometerEvent()
{
}

// 0x35b0ec
AccelerometerEvent::AccelerometerEvent(void *sender, float x, float y, float z) : InputEvent(sender, nullptr)
{
    m_fX = x;
    m_fY = y;
    m_fZ = z;
}

// 0x35a9e4
void *AccelerometerEvent::InstantiateClass()
{
    return new AccelerometerEvent();
}

} }

using NamcoWorks::System::Kernel::Root;

// 0x35b140
void SendAccelerometerEvent(float x, float y, float z)
{
    if (Root::Events() != nullptr) {
        Root::Events()->BroadcastEvent(new NamcoWorks::Grin::AccelerometerEvent(nullptr, x, y, z));
    }
}

// 0x35b1c8
void SendKeyFromVirtualKeyboard(int key, int character, bool pressed)
{
    if (Root::Events() != nullptr) {
        Root::Events()->BroadcastEvent(new NamcoWorks::Grin::KeyEvent(key, character, pressed));
    }
}

// 0x35b284
void SendTrackBallEvent(float x, float y, bool pressed)
{
    if (Root::Events() != nullptr) {
        Root::Events()->BroadcastEvent(new NamcoWorks::Grin::TrackBallEvent(x, y, pressed));
    }
}
