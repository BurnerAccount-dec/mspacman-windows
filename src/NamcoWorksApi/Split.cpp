// NamcoWorksApi::Split, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorksApi/Split.h"
#include <cstring>

namespace NamcoWorksApi {

using Types::Array;
using Types::String;
using Types::StringUTF8;

// 0x37e0ac: room is reserved for (delimiters found + 1) pieces. Each round takes the text up to the nearest delimiter
// (the original length when there is none, which then takes all that is left) and deletes it with the delimiter.
void Split(const String &text, const char *delimiters, Array<String> &pieces)
{
    String rest(text);
    int length = text.Length();
    int count = 1;
    size_t delimiterCount = strlen(delimiters);
    for (unsigned int i = 0; (int)i < text.Length(); i++) {
        const char &c = text[i];
        for (long j = 0; (int)j < (int)delimiterCount; j++) {
            if (delimiters[j] == c)
                count++;
        }
    }
    if (pieces.m_Items.capacity() < (size_t)(unsigned long)(long)count)
        pieces.m_Items.reserve((size_t)(long)count);
    while (rest.Length() != 0) {
        int at = length;
        for (long j = 0; (int)j < (int)delimiterCount; j++) {
            int found = rest.Find(delimiters[j], 0);
            if (found < 0 || at <= found)
                found = at;
            at = found;
        }
        if ((at < length && -1 < at) || (at = rest.Length(), -1 < at)) {
            pieces.Add(rest.Substring(0, (unsigned int)at));
            rest.Delete(0, (unsigned int)(at + 1));
        }
    }
}

// 0x3a802c
void Split(const StringUTF8 &text, const char *delimiters, Array<StringUTF8> &pieces)
{
    StringUTF8 rest(text);
    int length = text.Length();
    int count = 1;
    size_t delimiterCount = strlen(delimiters);
    for (int i = 0; i < text.Length(); i++) {
        const char *c = (const char *)&text[i];
        for (long j = 0; (int)j < (int)delimiterCount; j++) {
            if (delimiters[j] == *c)
                count++;
        }
    }
    pieces.m_Items.reserve((size_t)(long)count);
    while (rest.Length() != 0) {
        int at = length;
        for (long j = 0; (int)j < (int)delimiterCount; j++) {
            int found = rest.Find((int)(unsigned char)delimiters[j]);
            if (found < 0 || at <= found)
                found = at;
            at = found;
        }
        if ((at < length && -1 < at) || (at = rest.Length(), -1 < at)) {
            StringUTF8 piece = rest.Substring(0, (unsigned int)at);
            pieces.Add(piece);
            rest.Delete(0, (unsigned int)(at + 1));
        }
    }
}

}
