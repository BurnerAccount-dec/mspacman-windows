// NamcoWorks::Grin input events (libfmk.so, arm64): what the platform layer broadcasts for touches, keys, the
// trackball and the accelerometer, for the desktop to read in its next update.
#pragma once
#include "NamcoWorks/System/Events/EventDispatcher.h"

namespace NamcoWorks { namespace Grin {

class InputEvent : public System::Events::GenericEvent
{
public:
    static System::Reflection::ClassDesc *CD;

    InputEvent();
    InputEvent(void *sender, void *param1);
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~InputEvent() override;
};

// one finger's touch (0x50 bytes)
class TouchInputEvent : public InputEvent
{
public:
    short m_iType;          // 0x3c: as TouchOutputEvent's
    short m_iIndex;         // 0x3e: the finger
    short m_iX;             // 0x40: screen pixels
    short m_iY;             // 0x42
    long long m_nTime;      // 0x48: milliseconds

    static System::Reflection::ClassDesc *CD;

    TouchInputEvent();
    TouchInputEvent(void *sender, short type, short index, short x, short y);
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~TouchInputEvent() override;
};

// a key (0x48 bytes)
class KeyEvent : public InputEvent
{
public:
    int m_iKey;             // 0x3c
    int m_iCharacter;       // 0x40
    bool m_bPressed;        // 0x44

    static System::Reflection::ClassDesc *CD;

    KeyEvent();
    KeyEvent(int key, int character, bool pressed);
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~KeyEvent() override;
};

// the trackball (0x48 bytes)
class TrackBallEvent : public InputEvent
{
public:
    bool m_bPressed;        // 0x3c
    float m_fX;             // 0x40
    float m_fY;             // 0x44

    static System::Reflection::ClassDesc *CD;

    TrackBallEvent();
    TrackBallEvent(float x, float y, bool pressed);
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~TrackBallEvent() override;
};

// the accelerometer (0x48 bytes)
class AccelerometerEvent : public InputEvent
{
public:
    float m_fX;             // 0x3c
    float m_fY;             // 0x40
    float m_fZ;             // 0x44

    static System::Reflection::ClassDesc *CD;

    AccelerometerEvent();
    AccelerometerEvent(void *sender, float x, float y, float z);
    static void *InstantiateClass();
    System::Reflection::ClassDesc *GetCD() override;
    bool IsKindOf(char *name) override;
    bool IsKindOf(System::Reflection::ClassDesc *desc) override;
    ~AccelerometerEvent() override;
};

} }

// The platform layer's calls (libfmk.so's own, outside any namespace): each broadcasts its event when the kernel runs
void SendAccelerometerEvent(float x, float y, float z);
void SendKeyFromVirtualKeyboard(int key, int character, bool pressed);
void SendTrackBallEvent(float x, float y, bool pressed);
