// NamcoWorks::System::Crypter::CrypterClass
// Only the byte decryption the streams use so far; the class's reflection members (GetCD, GetDescription, IsKindOf,
// InstantiateClass) come with NamcoWorks::Reflection.
#pragma once

namespace NamcoWorks { namespace System { namespace Crypter {

class CrypterClass
{
public:
    static void DecryptByteArray(unsigned char *bytes, int count);
};

} } }
