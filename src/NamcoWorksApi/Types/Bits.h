// NamcoWorksApi::Types::Bits (libfmk.so, arm64): a set of up to 128 flags, kept in its own 16 bytes. The game
// reads and writes the bytes directly; only the constructor has code of its own.
#pragma once

namespace NamcoWorksApi { namespace Types {

class Bits
{
public:
    unsigned char m_Bytes[16];  // 0x00
    int m_nBytes;               // 0x10: the bytes in use, enough for the bits asked for

    Bits(const int &bits);

    bool Get(int bit) const { return (m_Bytes[bit >> 3] >> (bit & 7) & 1) != 0; }
    void Set(int bit, bool value)
    {
        if (value) m_Bytes[bit >> 3] |= (unsigned char)(1 << (bit & 7));
        else m_Bytes[bit >> 3] &= (unsigned char)~(1 << (bit & 7));
    }
};

} }
