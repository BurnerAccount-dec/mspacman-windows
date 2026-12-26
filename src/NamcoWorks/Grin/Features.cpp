// NamcoWorks::Grin::Features, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/Features.h"

namespace NamcoWorks { namespace Grin { namespace Features {

using System::Reflection::ClassDesc;
using System::Reflection::ClassLibrary;

ClassDesc *SupportsKeyInput::CD;
ClassDesc *SupportsTrackBallInput::CD;
ClassDesc *SupportsAccelerometerInput::CD;

// 0x2b34c4
ClassDesc *SupportsKeyInput::GetCD()
{
    return CD;
}

// 0x3574ac
bool SupportsKeyInput::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x357464
bool SupportsKeyInput::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x2b34d4
ClassDesc *SupportsTrackBallInput::GetCD()
{
    return CD;
}

// 0x357530
bool SupportsTrackBallInput::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x3574e8
bool SupportsTrackBallInput::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

// 0x2b34e4
ClassDesc *SupportsAccelerometerInput::GetCD()
{
    return CD;
}

// 0x3575b4
bool SupportsAccelerometerInput::IsKindOf(char *name)
{
    return IsKindOf(ClassLibrary::Instance()->GetClassDesc(name));
}

// 0x35756c
bool SupportsAccelerometerInput::IsKindOf(ClassDesc *desc)
{
    return ClassLibrary::Instance()->IsKindOf(GetCD(), desc);
}

} } }
