// NamcoWorksApi::Types::StringUTF8, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorksApi/Types/StringUTF8.h"
#include "Platform/Posix.h"
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace NamcoWorksApi { namespace Types {

bool StringUTF8::m_bUseMemoryPool;
StringUTF8 StringUTF8::EmptyString;

// 0x5bbe10: Printf's buffer, shared by every StringUTF8
static char s_PrintfBuffer[0x800];

// 0x2d87d4: back to 8-bit text. A value below 0x80 as a signed int is one byte, so the packed 4-byte characters
// (lead byte 0xF0 and up) come out as their last byte only; 0x80-0xFF with no second byte writes nothing.
char *StringUTF8::directconv(const int *chars, int count) const
{
    char *bytes = new char[(long)(count << 2)];
    int length = 0;
    for (long i = 0; (int)i < count; i++) {
        unsigned int c = (unsigned int)chars[i];
        if ((int)c < 0x80) {
            bytes[length] = (char)c;
            length++;
        } else if (c >> 24 == 0) {
            if ((c >> 16 & 0xff) == 0) {
                if ((c >> 8 & 0xff) != 0) {
                    bytes[length] = (char)(c >> 8);
                    bytes[length + 1] = (char)c;
                    length += 2;
                }
            } else {
                bytes[length] = (char)(c >> 16);
                bytes[length + 1] = (char)(c >> 8);
                bytes[length + 2] = (char)c;
                length += 3;
            }
        } else {
            bytes[length] = (char)(c >> 24);
            bytes[length + 1] = (char)(c >> 16);
            bytes[length + 2] = (char)(c >> 8);
            bytes[length + 3] = (char)c;
            length += 4;
        }
    }
    char *text = new char[(long)(length + 1)];
    memcpy(text, bytes, (long)length);
    text[length] = '\0';
    delete[] bytes;
    return text;
}

// 0x2d88dc
void StringUTF8::updatecharbuffer()
{
    if (m_szBuffer != nullptr) {
        delete[] m_szBuffer;
        m_szBuffer = nullptr;
    }
    m_szBuffer = directconv(m_pChars, m_nLength);
}

// 0x2d8918: count -1 (or more than the text has) takes the whole text; each UTF-8 sequence becomes one packed int,
// its length read from the lead byte alone
void StringUTF8::copy(const char *text, int count)
{
    if (m_pChars != nullptr) {
        delete[] m_pChars;
        m_pChars = nullptr;
    }
    int length = 0;
    if (text != nullptr)
        length = (int)strlen(text);
    if (length <= count || count == -1)
        count = length;
    m_nLength = 0;
    if (count != 0) {
        int *chars = new int[(long)(count + 1)];
        int *at = chars;
        int step;
        for (int i = 0; i < count; i += step) {
            unsigned char lead = (unsigned char)text[i];
            if ((signed char)lead < 0) {
                if ((lead & 0xf0) == 0xf0) {
                    step = 4;
                    *at = (int)((unsigned int)(unsigned char)text[(long)i + 3] | (unsigned int)lead << 24 |
                                (unsigned int)(unsigned char)text[(long)i + 1] << 16 |
                                (unsigned int)(unsigned char)text[(long)i + 2] << 8);
                } else if ((lead & 0xe0) == 0xe0) {
                    step = 3;
                    *at = (int)((unsigned int)(unsigned char)text[(long)i + 2] | (unsigned int)lead << 16 |
                                (unsigned int)(unsigned char)text[(long)i + 1] << 8);
                } else {
                    step = 2;
                    *at = (int)((unsigned int)lead << 8 | (unsigned int)(unsigned char)text[(long)i + 1]);
                }
            } else {
                *at = lead;
                step = 1;
            }
            at++;
            m_nLength++;
        }
        chars[m_nLength] = 0;
        m_pChars = new int[(long)(m_nLength + 1)];
        memcpy(m_pChars, chars, (size_t)(m_nLength + 1) << 2);
        delete[] chars;
    }
    updatecharbuffer();
}

// 0x2d8a9c
void StringUTF8::copy(const int *chars, int count)
{
    if (m_pChars != nullptr) {
        delete[] m_pChars;
        m_pChars = nullptr;
    }
    if (chars == nullptr) {
        m_nLength = 0;
    } else {
        m_nLength = count;
        m_pChars = new int[(long)(count + 1)];
        memcpy(m_pChars, chars, (size_t)(m_nLength + 1) << 2);
    }
    updatecharbuffer();
}

// 0x2d8d74
void StringUTF8::copy(const StringUTF8 &other)
{
    if (m_pChars != nullptr) {
        delete[] m_pChars;
        m_pChars = nullptr;
    }
    m_nLength = other.Length();
    m_pChars = new int[(long)(m_nLength + 1)];
    if (other.m_pChars != nullptr)
        memcpy(m_pChars, other.m_pChars, (size_t)(m_nLength + 1) << 2);
    updatecharbuffer();
}

// 0x2d8b20: does nothing in the game
void StringUTF8::wcopy(const wchar_t *)
{
}

// 0x2d8b24
StringUTF8::StringUTF8()
{
    m_pChars = nullptr;
    m_nLength = 0;
    m_szBuffer = nullptr;
}

// 0x2d8b34
StringUTF8::StringUTF8(const char *text)
{
    m_pChars = nullptr;
    m_szBuffer = nullptr;
    m_nLength = 0;
    copy(text, -1);
    updatecharbuffer();
}

// 0x2d8c54
StringUTF8::StringUTF8(const char *text, int count)
{
    m_pChars = nullptr;
    m_szBuffer = nullptr;
    m_nLength = 0;
    copy(text, count);
    updatecharbuffer();
}

// 0x2d8c80
StringUTF8::StringUTF8(const String &text)
{
    m_pChars = nullptr;
    m_szBuffer = nullptr;
    m_nLength = 0;
    if (text.Length() != 0)
        copy(text.c_str(), -1);
    updatecharbuffer();
}

// 0x2d8cd4: the 8-bit copy is not made, so c_str() stays null until the next change
StringUTF8::StringUTF8(const int *chars, int count)
{
    m_szBuffer = nullptr;
    if (chars == nullptr) {
        m_pChars = nullptr;
        m_nLength = 0;
    } else {
        m_pChars = new int[(long)(count + 1)];
        size_t bytes = (size_t)(unsigned int)count << 2;
        m_nLength = count;
        memcpy(m_pChars, chars, bytes);
        *(int *)((char *)m_pChars + bytes) = 0;
    }
}

// 0x2d8df0: copying an empty string leaves c_str() null
StringUTF8::StringUTF8(const StringUTF8 &other)
{
    m_pChars = nullptr;
    m_szBuffer = nullptr;
    m_nLength = 0;
    if (other.Length() != 0) {
        m_nLength = other.Length();
        m_pChars = new int[(long)(m_nLength + 1)];
        memcpy(m_pChars, other.m_pChars, (size_t)(m_nLength + 1) << 2);
        updatecharbuffer();
    }
}

// 0x2d982c
StringUTF8::StringUTF8(const int &value)
{
    m_pChars = nullptr;
    m_szBuffer = nullptr;
    m_nLength = 0;
    Printf("%d", value);
}

// 0x2d98b4: printed with "%d" as well
StringUTF8::StringUTF8(const unsigned int &value)
{
    m_pChars = nullptr;
    m_szBuffer = nullptr;
    m_nLength = 0;
    Printf("%d", value);
}

// 0x2d98d4
StringUTF8::StringUTF8(const long &value)
{
    m_pChars = nullptr;
    m_szBuffer = nullptr;
    m_nLength = 0;
    Printf("%ld", value);
}

// 0x2d98f4
StringUTF8::StringUTF8(const unsigned long &value)
{
    m_pChars = nullptr;
    m_szBuffer = nullptr;
    m_nLength = 0;
    Printf("%lu", value);
}

// 0x2d9914
StringUTF8::StringUTF8(const float &value)
{
    m_pChars = nullptr;
    m_szBuffer = nullptr;
    m_nLength = 0;
    Printf("%.3f", (double)value);
}

// 0x2d9934
StringUTF8::StringUTF8(const double &value)
{
    m_pChars = nullptr;
    m_szBuffer = nullptr;
    m_nLength = 0;
    Printf("%.3f", value);
}

// 0x2b9614
StringUTF8::~StringUTF8()
{
    if (m_pChars != nullptr) {
        delete[] m_pChars;
        m_pChars = nullptr;
    }
    m_nLength = 0;
    if (m_szBuffer != nullptr)
        delete[] m_szBuffer;
}

// 0x2da570: always switches the pool off
void StringUTF8::UseMemoryPool(bool)
{
    m_bUseMemoryPool = false;
}

// 0x2d8d5c: 0 while there are no characters
int StringUTF8::Length() const
{
    if (m_pChars == nullptr)
        return 0;
    return m_nLength;
}

// 0x2d8fe8
const char *StringUTF8::c_str() const
{
    return m_szBuffer;
}

// 0x2da580
int *StringUTF8::GetBuffer()
{
    return m_pChars;
}

// 0x2d9e24: only shortens; the 8-bit copy is left as it was
void StringUTF8::SetLength(const int &length)
{
    if (length < Length()) {
        if (m_pChars != nullptr)
            m_pChars[length] = 0;
        m_nLength = length;
    }
}

// 0x2d8d50
int &StringUTF8::operator[](int index) const
{
    return m_pChars[index];
}

// 0x2d96c4
int StringUTF8::CharAt(int index)
{
    return m_pChars[index];
}

// 0x2d9df4: the low byte of the first character
char StringUTF8::First()
{
    if (Length() == 0)
        return 0;
    return *(char *)m_pChars;
}

// 0x2d9db0: the low byte of the last character
char StringUTF8::Last()
{
    if (Length() == 0)
        return 0;
    return *(char *)(m_pChars + (Length() - 1));
}

// 0x2d8e80
StringUTF8 StringUTF8::cat(const StringUTF8 &other)
{
    if (other.Length() == 0) {
        StringUTF8 result(*this);
        return StringUTF8(result);
    }
    unsigned int length = (unsigned int)Length();
    unsigned int otherLength = (unsigned int)other.Length();
    int total = (int)(length + otherLength);
    int *chars = new int[(long)(total + 1)];
    if ((int)length < 1) {
        if ((int)otherLength < 1)
            *chars = 0;
        else
            memcpy(chars, other.m_pChars, (size_t)otherLength << 2);
    } else {
        size_t bytes = (size_t)length << 2;
        memcpy(chars, m_pChars, bytes);
        if (other.Length() != 0) {
            for (long i = 0; (int)i < (int)otherLength; i++)
                *(int *)((char *)chars + i * 4 + bytes) = other[(int)i];
        }
    }
    chars[total] = 0;
    StringUTF8 result(chars, total);
    delete[] chars;
    return StringUTF8(result);
}

// 0x2da588
void StringUTF8::AddUTF8Char(int c)
{
    StringUTF8 one(" ");
    one[0] = c;
    *this += one;
}

// 0x2d9778
void StringUTF8::Printf(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vsprintf(s_PrintfBuffer, format, args);
    va_end(args);
    copy(s_PrintfBuffer, -1);
}

// 0x2d9248
StringUTF8 &StringUTF8::operator=(const char *text)
{
    copy(text, -1);
    return *this;
}

// 0x2d9324
StringUTF8 &StringUTF8::operator=(const StringUTF8 &other)
{
    copy(other.m_pChars, other.Length());
    return *this;
}

// 0x2d948c
StringUTF8 &StringUTF8::operator=(const String &text)
{
    copy(text.c_str(), -1);
    return *this;
}

// 0x2d94c0
StringUTF8 &StringUTF8::operator+=(const StringUTF8 &other)
{
    StringUTF8 joined = cat(other);
    copy(joined);
    return *this;
}

// 0x2d93e4
StringUTF8 StringUTF8::operator+(const StringUTF8 &other)
{
    StringUTF8 result;
    StringUTF8 joined = cat(other);
    result = joined;
    return result;
}

// 0x2d984c
StringUTF8 StringUTF8::operator+(int value)
{
    int number = value;
    StringUTF8 text(number);
    return *this + text;
}

// 0x2d90cc
bool StringUTF8::operator==(const StringUTF8 &other)
{
    return Equals(other.m_pChars, other.Length());
}

// 0x2d9170
bool StringUTF8::operator==(char *text)
{
    return Equals(text);
}

// 0x2d90ac
bool StringUTF8::operator!=(const StringUTF8 &other)
{
    return !Equals(other);
}

// 0x2d8ff0: compares the 8-bit copies with strcmp
bool StringUTF8::operator<(const StringUTF8 &other)
{
    return strcmp(c_str(), other.c_str()) < 0;
}

// 0x2d902c
bool StringUTF8::Equals(const int *chars, int count) const
{
    unsigned int length = (unsigned int)m_nLength;
    if (length != (unsigned int)count)
        return false;
    if (m_pChars == nullptr)
        return chars == nullptr;
    if (chars == nullptr)
        return false;
    return memcmp(m_pChars, chars, (size_t)length << 2) == 0;
}

// 0x2d9074
bool StringUTF8::Equals(const StringUTF8 &other) const
{
    return Equals(other.m_pChars, other.Length());
}

// 0x2d90d0: the lengths are compared first, counting bytes of the text against characters of this string
bool StringUTF8::Equals(const char *text) const
{
    if (m_pChars == nullptr)
        return text == nullptr;
    if (text == nullptr)
        return false;
    if ((size_t)(long)m_nLength != strlen(text))
        return false;
    StringUTF8 other(text);
    return Equals(other);
}

// 0x2d9174
bool StringUTF8::EqualsNC(const char *text) const
{
    if (m_pChars == nullptr)
        return text == nullptr;
    if (text == nullptr)
        return false;
    char *mine = directconv(m_pChars, m_nLength);
    bool equal = strcasecmp(mine, text) == 0;
    if (mine != nullptr)
        delete[] mine;
    return equal;
}

// 0x2d91e4
bool StringUTF8::EqualsNC(const StringUTF8 &other) const
{
    char *text = directconv(other.m_pChars, other.Length());
    bool equal = EqualsNC(text);
    if (text != nullptr)
        delete[] text;
    return equal;
}

// 0x2da3e0: case-insensitive for A-Z only
int StringUTF8::Compare(StringUTF8 &other)
{
    StringUTF8 *shorter = this;
    if (other.Length() < Length())
        shorter = &other;
    int count = shorter->Length();
    StringUTF8 mine(*this);
    mine.ToLowerCase();
    StringUTF8 theirs(other);
    theirs.ToLowerCase();
    for (int i = 0; i < count; i++) {
        if (mine[i] != theirs[i])
            return mine[i] <= theirs[i] ? -1 : 1;
    }
    if (other.Length() < Length())
        return 1;
    return Length() < other.Length() ? -1 : 0;
}

// 0x2d9954
int StringUTF8::Find(int c) const
{
    int length = Length();
    for (long i = 0; (int)i < length; i++) {
        if (m_pChars[i] == c)
            return (int)i;
    }
    return -1;
}

// 0x2d9cac: after a partial match fails the search goes on from the next character, without retrying the one
// that broke the match
int StringUTF8::Find(const StringUTF8 &text) const
{
    int length = m_nLength;
    int textLength = text.Length();
    if (textLength != 0) {
        int matched = 0;
        int found = -1;
        bool matching = false;
        for (long i = 0; (int)i < length; i++) {
            if (m_pChars[i] == text.m_pChars[matched]) {
                matched++;
                if (!matching)
                    found = (int)i;
                if (textLength <= matched)
                    return found;
                matching = true;
            } else {
                matched = 0;
                matching = false;
            }
        }
    }
    return -1;
}

// 0x2d9d54
int StringUTF8::Find(const char *text) const
{
    StringUTF8 other(text);
    return Find(other);
}

// 0x2da550
bool StringUTF8::Contains(const char *text)
{
    return Find(text) >= 0;
}

// 0x2d9f5c: "0x"/"0X" at the start reads hexadecimal (sscanf of the whole text, prefix included)
int StringUTF8::ToInt() const
{
    int value;
    if (m_pChars == nullptr) {
        value = 0;
    } else {
        char *text = directconv(m_pChars, m_nLength);
        if (Find("0x") == 0 || Find("0X") == 0) {
            StringUTF8 digits(*this);
            digits.Delete(0, 2);
            sscanf(text, "%x", (unsigned int *)&value);
            if (text != nullptr)
                delete[] text;
        } else {
            value = atoi(text);
            if (text != nullptr)
                delete[] text;
        }
    }
    return value;
}

// 0x2d9c54
float StringUTF8::ToFloat() const
{
    float value = 0.0f;
    if (m_pChars != nullptr && *m_pChars != 0) {
        char *text = directconv(m_pChars, m_nLength);
        value = (float)atof(text);
        if (text != nullptr)
            delete[] text;
    }
    return value;
}

// 0x2d96d0: a-z only; the 8-bit copy is left as it was
StringUTF8 &StringUTF8::ToUpperCase()
{
    int length = Length();
    for (long i = 0; (int)i < length; i++) {
        int c = m_pChars[i];
        if ((unsigned int)(c - 'a') < 26)
            m_pChars[i] = c - 0x20;
    }
    return *this;
}

// 0x2d9724: A-Z only; the 8-bit copy is left as it was
StringUTF8 &StringUTF8::ToLowerCase()
{
    int length = Length();
    for (long i = 0; (int)i < length; i++) {
        int c = m_pChars[i];
        if ((unsigned int)(c - 'A') < 26)
            m_pChars[i] = c + 0x20;
    }
    return *this;
}

// 0x2da2e4: as String::FormatID
void StringUTF8::FormatID()
{
    ToUpperCase();
    for (long i = 0; (int)i < Length(); i++) {
        int c = m_pChars[i];
        if (9 < (unsigned int)(c - '0') && 0x19 < (unsigned int)(c - 'A'))
            m_pChars[i] = '_';
    }
    unsigned int i = 0;
    bool previousUnderscore = false;
    while ((int)i < Length()) {
        if (m_pChars[(int)i] == '_') {
            if (previousUnderscore) {
                Delete(i, 1);
                i = 0xffffffff;
                previousUnderscore = false;
            } else {
                previousUnderscore = true;
            }
        } else {
            previousUnderscore = false;
        }
        i++;
    }
    if (Find("ID_") != 0)
        Insert(0, "ID_");
}

// 0x2d9518 (never called by the game): "start" is the index of the last leading space (0 when there is none) and
// copying begins after it, so a string that does not start with a space loses its first character. The result is
// always one character longer than what is copied; that last character is never written. The buffer is not freed.
StringUTF8 StringUTF8::Trim()
{
    int start = 0;
    for (int i = 0; i < m_nLength;) {
        int c = m_pChars[i];
        int at = i;
        i++;
        if (c != ' ')
            break;
        start = at;
    }
    int last = m_nLength - 1;
    int stop = last + 1;
    while (last >= 0 && m_pChars[last] == ' ') {
        last--;
        stop = last + 1;
    }
    int count = stop - start;
    int *chars = new int[(long)(count + 1)];
    for (int i = start + 1; i < stop; i++)
        chars[i - start - 1] = m_pChars[i];
    return StringUTF8(chars, count);
}

// 0x2d961c: end -1 (or past the end) goes to the end
StringUTF8 StringUTF8::Substring(unsigned int start, unsigned int end) const
{
    if (m_pChars == nullptr || Length() == 0 || (unsigned int)Length() <= start || end <= start)
        return StringUTF8();
    int count;
    if (end == 0xffffffff || (unsigned int)m_nLength <= end)
        count = (int)((unsigned int)m_nLength - start);
    else
        count = (int)(end - start);
    return StringUTF8(m_pChars + start, count);
}

// 0x2da190
void StringUTF8::Insert(int position, const char *text)
{
    int at = position;
    StringUTF8 head(m_pChars, m_nLength);
    head.SetLength(at);
    StringUTF8 tail(m_pChars + at, m_nLength - at);
    StringUTF8 middle(text);
    StringUTF8 joined = head + middle;
    StringUTF8 all = joined + tail;
    head = all;
    copy(head.m_pChars, head.Length());
}

// 0x2d9e74
void StringUTF8::Delete(unsigned int position, unsigned int count)
{
    StringUTF8 head(m_pChars, m_nLength);
    int at = (int)position;
    head.SetLength(at);
    int length = m_nLength;
    int end = (int)(position + count);
    if (length < end)
        end = length;
    StringUTF8 tail(m_pChars + end, length - end);
    StringUTF8 joined = head + tail;
    *this = joined;
}

// 0x2d99a8
int StringUTF8::RemoveCharacter(int c)
{
    int length = Length();
    int removed = 0;
    StringUTF8 result;
    unsigned int start = 0;
    for (long i = 0; (int)i < length; i++) {
        if (m_pChars[i] == c) {
            result += Substring(start, (unsigned int)i);
            start = (unsigned int)i + 1;
            removed++;
        }
    }
    if ((int)start < length)
        result += Substring(start, (unsigned int)length);
    copy(result);
    return removed;
}

// 0x2d9ad0
int StringUTF8::RemoveCharacterAt(int index)
{
    int length = Length();
    StringUTF8 result;
    int removed = 0;
    unsigned int start = 0;
    for (int i = 0; i < length; i++) {
        if (i == index) {
            if ((int)start < i)
                result += Substring(start, (unsigned int)i);
            start = (unsigned int)(index + 1);
            removed++;
        }
    }
    if (index < length)
        result += Substring(start, (unsigned int)length);
    copy(result);
    return removed;
}

// 0x2d9bf0: the 8-bit copy is left as it was
int StringUTF8::ReplaceCharacter(int from, int to)
{
    int length = Length();
    int replaced = 0;
    for (long i = 0; (int)i < length; i++) {
        if (m_pChars[i] == from) {
            m_pChars[i] = to;
            replaced++;
        }
    }
    return replaced;
}

} }
