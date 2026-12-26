// NamcoWorks::Grin::KeyBinding (libfmk.so, arm64): a key and a modifier key, as a button's shortcut. Nothing checks it.
#pragma once
#include "NamcoWorksApi/Types/String.h"

namespace NamcoWorks { namespace Grin {

class KeyBinding
{
public:
    int m_iKey;         // 0x0
    int m_iModifier;    // 0x4

    KeyBinding();
    KeyBinding(const KeyBinding &other);
    KeyBinding(const int &key, const int &modifier);
    ~KeyBinding();

    bool Check();
    void Set(const int &key, const int &modifier);
    NamcoWorksApi::Types::String KeyToString(int key);
    NamcoWorksApi::Types::String ToString();
};

} }
