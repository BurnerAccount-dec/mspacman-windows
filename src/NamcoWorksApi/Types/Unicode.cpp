#include "NamcoWorksApi/Types/Unicode.h"
#include <cstring>

namespace NamcoWorksApi { namespace Types {

const unsigned char Unicode::trailingBytesForUTF8[256] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5
};

const unsigned int Unicode::offsetsFromUTF8[6] = { 0x00000000u, 0x00003080u, 0x000E2080u, 0x03C82080u, 0xFA082080u, 0x82082080u };

// 0x2da5f8: lengths 1 to 4 only
bool Unicode::isLegalUTF8(const unsigned char *source, int length)
{
    unsigned char a;
    const unsigned char *srcptr = source + length;
    switch (length) {
    default:
        return false;
    case 4:
        if ((a = (*--srcptr)) < 0x80 || a > 0xBF)
            return false;
        // fall through
    case 3:
        if ((a = (*--srcptr)) < 0x80 || a > 0xBF)
            return false;
        // fall through
    case 2:
        if ((a = (*--srcptr)) > 0xBF)
            return false;
        switch (*source) {
        case 0xE0: if (a < 0xA0) return false; break;
        case 0xED: if (a > 0x9F) return false; break;
        case 0xF0: if (a < 0x90) return false; break;
        case 0xF4: if (a > 0x8F) return false; break;
        default: if (a < 0x80) return false;
        }
        // fall through
    case 1:
        if (*source >= 0x80 && *source < 0xC2)
            return false;
    }
    if (*source > 0xF4)
        return false;
    return true;
}

// 0x2da6f4
int Unicode::ConvertUTF8toUTF32(const unsigned char **sourceStart, const unsigned char *sourceEnd,
                                unsigned int **targetStart, unsigned int *targetEnd, _E_CONVERSION_FLAGS flags)
{
    int result = conversionOK;
    const unsigned char *source = *sourceStart;
    unsigned int *target = *targetStart;
    while (source < sourceEnd) {
        unsigned int ch = 0;
        unsigned short extraBytesToRead = trailingBytesForUTF8[*source];
        if (source + extraBytesToRead >= sourceEnd) {
            result = sourceExhausted;
            break;
        }
        if (!isLegalUTF8(source, extraBytesToRead + 1)) {
            result = sourceIllegal;
            break;
        }
        switch (extraBytesToRead) {
        case 5: ch += *source++; ch <<= 6; // fall through
        case 4: ch += *source++; ch <<= 6; // fall through
        case 3: ch += *source++; ch <<= 6; // fall through
        case 2: ch += *source++; ch <<= 6; // fall through
        case 1: ch += *source++; ch <<= 6; // fall through
        case 0: ch += *source++;
        }
        ch -= offsetsFromUTF8[extraBytesToRead];
        if (target >= targetEnd) {
            source -= (extraBytesToRead + 1);
            result = targetExhausted;
            break;
        }
        if (ch <= 0x10FFFF) {
            if (ch >= 0xD800 && ch <= 0xDFFF) {
                if (flags == strictConversion) {
                    source -= (extraBytesToRead + 1);
                    result = sourceIllegal;
                    break;
                }
                *target++ = 0xFFFD;
            } else {
                *target++ = ch;
            }
        } else {
            result = sourceIllegal;
            *target++ = 0xFFFD;
        }
    }
    *sourceStart = source;
    *targetStart = target;
    return result;
}

// 0x2da8d8: the bytes are kept from the highest down, the zero ones left out
void Unicode::UTF32toUTF8arr(unsigned int packed, unsigned char *bytes, int &length)
{
    unsigned char kept[4];
    int zeros = 0;
    int count = 0;
    for (int shift = 24; shift >= 0; shift -= 8) {
        unsigned char byte = (unsigned char)(packed >> shift);
        if (byte != 0)
            kept[count++] = byte;
        else
            zeros++;
    }
    for (int i = 0; i < zeros; i++)
        kept[3 - i] = 0;
    memcpy(bytes, kept, (size_t)(4 - zeros));
    bytes[4 - zeros] = 0;
    length = 4 - zeros;
}

// 0x2da9c0: one code point at most is written; it starts as the packed value
unsigned int Unicode::UTF8ToUTF32(const unsigned int &packed)
{
    int length = 0;
    unsigned char bytes[5];
    UTF32toUTF8arr(packed, bytes, length);
    const unsigned char *source = bytes;
    unsigned int result = packed;
    unsigned int *target = &result;
    ConvertUTF8toUTF32(&source, bytes + length, &target, &result + 1, strictConversion);
    return result;
}

} }
