#include "NamcoWorks/System/Crypter/CrypterClass.h"

namespace NamcoWorks { namespace System { namespace Crypter {

// 0x2cd62c: every byte rotated right by 3
void CrypterClass::DecryptByteArray(unsigned char *bytes, int count)
{
    for (long i = 0; (int)i < count; i++)
        bytes[i] = (unsigned char)(bytes[i] >> 3 | bytes[i] << 5);
}

} } }
