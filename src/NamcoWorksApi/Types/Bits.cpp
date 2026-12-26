// NamcoWorksApi::Types::Bits, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorksApi/Types/Bits.h"
#include <string.h>

namespace NamcoWorksApi { namespace Types {

// 0x2c16c4: only the bytes in use are cleared
Bits::Bits(const int &bits)
{
    m_nBytes = 0;
    m_nBytes = (bits >> 3) + ((bits & 7) != 0 ? 1 : 0);
    memset(m_Bytes, 0, (size_t)(long long)m_nBytes);
}

} }
