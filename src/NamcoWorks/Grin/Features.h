// NamcoWorks::Grin::Features (libfmk.so, arm64): the input interfaces a widget can have besides touches. The desktop
// hands key, trackball and accelerometer events to the focused widget, or the nearest parent with the interface.
#pragma once
#include "NamcoWorks/System/Reflection/ClassLibrary.h"

namespace NamcoWorks { namespace Grin { namespace Features {

class SupportsKeyInput
{
public:
    static System::Reflection::ClassDesc *CD;

    virtual System::Reflection::ClassDesc *GetCD();
    virtual bool IsKindOf(char *name);
    virtual bool IsKindOf(System::Reflection::ClassDesc *desc);
    virtual ~SupportsKeyInput() {}
    virtual bool OnKeyInput(int key, int character, bool pressed) = 0;     // 0x28
};

class SupportsTrackBallInput
{
public:
    static System::Reflection::ClassDesc *CD;

    virtual System::Reflection::ClassDesc *GetCD();
    virtual bool IsKindOf(char *name);
    virtual bool IsKindOf(System::Reflection::ClassDesc *desc);
    virtual ~SupportsTrackBallInput() {}
    virtual bool OnTrackballEvent(bool pressed, float x, float y) = 0;     // 0x28
};

class SupportsAccelerometerInput
{
public:
    static System::Reflection::ClassDesc *CD;

    virtual System::Reflection::ClassDesc *GetCD();
    virtual bool IsKindOf(char *name);
    virtual bool IsKindOf(System::Reflection::ClassDesc *desc);
    virtual ~SupportsAccelerometerInput() {}
    virtual bool OnAccelerometerEvent(float x, float y, float z) = 0;      // 0x28
};

} } }
