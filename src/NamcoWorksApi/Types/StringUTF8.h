// NamcoWorksApi::Types::StringUTF8
// Keeps one int per character, holding that character's UTF-8 bytes packed together (not a decoded code point:
// "é" (C3 A9) is stored as 0xC3A9), plus an 8-bit copy of the text for c_str().
#pragma once
#include "NamcoWorksApi/Types/String.h"

namespace NamcoWorksApi { namespace Types {

class StringUTF8
{
public:
    char *m_szBuffer;   // 0x00: the 8-bit text, rebuilt by updatecharbuffer()
    int *m_pChars;      // 0x08: one int per character, zero after the last one
    int m_nLength;      // 0x10

    static bool m_bUseMemoryPool;
    static StringUTF8 EmptyString;

    StringUTF8();
    StringUTF8(const char *text);
    StringUTF8(const char *text, int count);
    StringUTF8(const String &text);
    StringUTF8(const StringUTF8 &other);
    StringUTF8(const int *chars, int count);
    StringUTF8(const int &value);
    StringUTF8(const unsigned int &value);
    StringUTF8(const long &value);
    StringUTF8(const unsigned long &value);
    StringUTF8(const float &value);
    StringUTF8(const double &value);
    ~StringUTF8();

    static void UseMemoryPool(bool use);

    int Length() const;
    const char *c_str() const;
    int *GetBuffer();
    void SetLength(const int &length);
    int &operator[](int index) const;
    int CharAt(int index);
    char First();
    char Last();

    void copy(const char *text, int count);
    void copy(const int *chars, int count);
    void copy(const StringUTF8 &other);
    void wcopy(const wchar_t *text);
    StringUTF8 cat(const StringUTF8 &other);
    void AddUTF8Char(int c);
    void Printf(const char *format, ...);

    StringUTF8 &operator=(const char *text);
    StringUTF8 &operator=(const StringUTF8 &other);
    StringUTF8 &operator=(const String &text);
    StringUTF8 &operator+=(const StringUTF8 &other);
    StringUTF8 operator+(const StringUTF8 &other);
    StringUTF8 operator+(int value);
    bool operator==(const StringUTF8 &other);
    bool operator==(char *text);
    bool operator!=(const StringUTF8 &other);
    bool operator<(const StringUTF8 &other);

    bool Equals(const int *chars, int count) const;
    bool Equals(const StringUTF8 &other) const;
    bool Equals(const char *text) const;
    bool EqualsNC(const char *text) const;
    bool EqualsNC(const StringUTF8 &other) const;
    int Compare(StringUTF8 &other);
    int Find(int c) const;
    int Find(const StringUTF8 &text) const;
    int Find(const char *text) const;
    bool Contains(const char *text);

    int ToInt() const;
    float ToFloat() const;
    StringUTF8 &ToUpperCase();
    StringUTF8 &ToLowerCase();
    void FormatID();
    StringUTF8 Trim();
    StringUTF8 Substring(unsigned int start, unsigned int end) const;
    void Insert(int position, const char *text);
    void Delete(unsigned int position, unsigned int count);
    int RemoveCharacter(int c);
    int RemoveCharacterAt(int index);
    int ReplaceCharacter(int from, int to);

    char *directconv(const int *chars, int count) const;
    void updatecharbuffer();
};

} }
