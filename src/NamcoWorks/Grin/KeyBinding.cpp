// NamcoWorks::Grin::KeyBinding, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorks/Grin/KeyBinding.h"

namespace NamcoWorks { namespace Grin {

using NamcoWorksApi::Types::String;

// 0x2dc54c
KeyBinding::KeyBinding()
{
    m_iModifier = 0;
    m_iKey = 0;
}

// 0x2dc558
KeyBinding::KeyBinding(const KeyBinding &other)
{
    m_iKey = other.m_iKey;
    m_iModifier = other.m_iModifier;
}

// 0x2dc56c
KeyBinding::KeyBinding(const int &key, const int &modifier)
{
    m_iKey = key;
    m_iModifier = modifier;
}

// 0x2dc580
KeyBinding::~KeyBinding()
{
}

// 0x2dc584: never pressed
bool KeyBinding::Check()
{
    return false;
}

// 0x2dc58c
void KeyBinding::Set(const int &key, const int &modifier)
{
    m_iKey = key;
    m_iModifier = modifier;
}

// 0x32b294: a capital letter, or SPC for the space; nothing for other keys
String KeyBinding::KeyToString(int key)
{
    String text;
    if ((unsigned int)(key - 0x41) < 0x1a) {
        text.Printf("%c", key);
    } else if (key == 0x20) {
        text = "SPC";
    }
    return text;
}

// 0x336440: the key and the modifier, joined by +
String KeyBinding::ToString()
{
    String text;
    if (0 < m_iKey) {
        text = KeyToString(m_iKey);
    }
    if (0 < m_iModifier) {
        if (0 < m_iKey) {
            text += String("+");
        }
        text += KeyToString(m_iModifier);
    }
    return text;
}

} }
