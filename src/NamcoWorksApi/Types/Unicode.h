// NamcoWorksApi::Types::Unicode (libfmk.so, arm64): UTF-8 to UTF-32, after Unicode, Inc.'s ConvertUTF.c
#pragma once

namespace NamcoWorksApi { namespace Types {

class Unicode
{
public:
    enum _E_CONVERSION_FLAGS { strictConversion = 0, lenientConversion = 1 };
    enum ConversionResult { conversionOK = 0, sourceExhausted = 1, targetExhausted = 2, sourceIllegal = 3 };

    static const unsigned char trailingBytesForUTF8[256];  // 0x3afa60
    static const unsigned int offsetsFromUTF8[6];          // 0x3afb60

    static bool isLegalUTF8(const unsigned char *source, int length);
    static int ConvertUTF8toUTF32(const unsigned char **sourceStart, const unsigned char *sourceEnd,
                                  unsigned int **targetStart, unsigned int *targetEnd, _E_CONVERSION_FLAGS flags);
    // The bytes of a packed character (the engine keeps UTF-8 characters as their bytes in one int, the first byte
    // highest), without its zero bytes, then a terminating 0; length is the number of bytes
    static void UTF32toUTF8arr(unsigned int packed, unsigned char *bytes, int &length);
    // A packed UTF-8 character's code point; the packed value itself when it is not valid UTF-8
    static unsigned int UTF8ToUTF32(const unsigned int &packed);
};

} }
