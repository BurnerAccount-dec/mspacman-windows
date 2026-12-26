// NamcoWorksApi::Types::String, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorksApi/Types/String.h"
#include "Platform/Posix.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>

namespace NamcoWorksApi { namespace Types {

String::String() {}

String::String(const String &other) : std::string()
{
    if (&other != this)
        assign(other.data(), other.size());
}

String::String(const char *text)
{
    if (text != nullptr)
        std::string::operator=(text);
}

String::String(const char *text, unsigned int count)
{
    insert(0, text, count);
}

String::String(const char *first, const char *second)
{
    if (first == nullptr) {
        if (second != nullptr)
            std::string::operator=(second);
    } else {
        std::string::operator=(first);
        if (second != nullptr)
            append(second);
    }
}

String::String(int value)
{
    char buffer[24];
    sprintf(buffer, "%d", value);
    std::string::operator=(buffer);
}

String::String(long value)
{
    char buffer[40];
    sprintf(buffer, "%ld", value);
    std::string::operator=(buffer);
}

String::String(unsigned long long value)
{
    char buffer[24];
    sprintf(buffer, "%llu", value);
    std::string::operator=(buffer);
}

String::String(const float &value)
{
    char buffer[40];
    sprintf(buffer, "%.3f", (double)value);
    std::string::operator=(buffer);
}

String::String(const double &value)
{
    char buffer[40];
    sprintf(buffer, "%.3f", value);
    std::string::operator=(buffer);
}

String::~String() {}

int String::Length() const
{
    return (int)size();
}

bool String::IsEmpty() const
{
    return Length() == 0;
}

const char *String::c_str() const
{
    return std::string::c_str();
}

void String::clear()
{
    std::string::clear();
}

void String::copy(const char *text)
{
    assign(text, strlen(text));
}

// 0x325af0: grows with zero bytes, or cuts the string to the given length
void String::SetLength(int length)
{
    resize((size_t)(long)length, '\0');
}

char &String::operator[](unsigned int index)
{
    return std::string::operator[](index);
}

const char &String::operator[](unsigned int index) const
{
    return std::string::operator[](index);
}

char String::CharAt(int index)
{
    return data()[index];
}

char String::First()
{
    if (Length() == 0)
        return 0;
    return data()[0];
}

char String::Last()
{
    int length = Length();
    if (length == 0)
        return 0;
    return data()[length - 1];
}

String &String::operator=(const char *text)
{
    if (text == nullptr)
        std::string::clear();
    else
        std::string::operator=(text);
    return *this;
}

String &String::operator=(const String &other)
{
    if (&other != this)
        assign(other.data(), other.size());
    return *this;
}

String &String::operator+=(const String &other)
{
    append(other.data(), other.size());
    return *this;
}

String String::operator+(const String &other) const
{
    String result(*this);
    result += other;
    return result;
}

String String::operator+(int value) const
{
    String result(*this);
    result += String(value);
    return result;
}

bool String::operator==(const char *text) const
{
    if (text != nullptr)
        return compare(text) == 0;
    return size() == 0;
}

bool String::operator==(const String &other) const
{
    size_t length = size();
    if (length != other.size())
        return false;
    return memcmp(data(), other.data(), length) == 0;
}

bool String::operator!=(const String &other) const
{
    return !(*this == other);
}

bool String::operator<(const String &other) const
{
    return compare(other) < 0;
}

bool String::Equals(const char *text) const
{
    return *this == text;
}

bool String::Equals(const String &other) const
{
    return *this == other;
}

bool String::EqualsNC(const char *text) const
{
    bool empty = size() == 0;
    if (empty && text != nullptr)
        return false;
    if (!empty && text == nullptr)
        return false;
    if (empty && text == nullptr)
        return true;
    return strcasecmp(std::string::c_str(), text) == 0;
}

bool String::EqualsNC(const String &other) const
{
    if ((long)size() != (long)other.Length())
        return false;
    if (size() == 0)
        return true;
    return strcasecmp(std::string::c_str(), other.std::string::c_str()) == 0;
}

// 0x3222f4: the comparison uses strlen of the other string, so it stops at its first zero byte
int String::Compare(const String &other)
{
    const char *text = other.std::string::c_str();
    int result = std::string::compare(0, size(), text, strlen(text));
    if (result < 0)
        return -1;
    return result != 0 ? 1 : 0;
}

int String::CompareFirst(const char *text, int count) const
{
    bool empty = size() == 0;
    if (empty && text != nullptr)
        return -1;
    if ((!empty && text == nullptr) || (empty && text == nullptr))
        return 1;
    size_t length = size();
    if (count != -1 && (size_t)(long)count < length)
        length = (size_t)(long)count;
    return std::string::compare(0, length, text, strlen(text));
}

int String::CompareFirstNoCase(const char *text, int count) const
{
    bool empty = size() == 0;
    if (empty && text != nullptr)
        return -1;
    if ((!empty && text == nullptr) || (empty && text == nullptr))
        return 1;
    int length = Length();
    if (count != -1 && count < length)
        length = count;
    return strncasecmp(std::string::c_str(), text, (size_t)(long)length) == 0;
}

int String::Find(char c, unsigned long start) const
{
    return (int)find(c, start);
}

int String::Find(const char *text) const
{
    return (int)find(text, 0, strlen(text));
}

int String::Find(const String &text) const
{
    const char *chars = text.c_str();
    return (int)find(chars, 0, strlen(chars));
}

int String::FindNoCase(const char *text) const
{
    if (size() == 0 || text == nullptr)
        return -1;
    unsigned int length = (unsigned int)Length();
    size_t textLength = strlen(text);
    unsigned int count = (unsigned int)textLength;
    if (length < count)
        return -1;
    if (count == 0)
        return 0;
    unsigned int i = 0;
    do {
        if (strncasecmp(data() + i, text, textLength & 0xffffffff) == 0)
            return (int)i;
        i++;
    } while (i <= length - count);
    return -1;
}

int String::RFind(const char *text, int start) const
{
    size_t from = start == -1 ? std::string::npos : (size_t)(long)start;
    return (int)rfind(text, from, strlen(text));
}

bool String::Contains(const char *text) const
{
    return Find(text) >= 0;
}

// 0x322754: "0x"/"0X" at the start reads the rest as hexadecimal
int String::ToInt() const
{
    const char *chars = std::string::c_str();
    if (*chars == '\0')
        return 0;
    if (Find("0x") == 0 || Find("0X") == 0) {
        unsigned int value = 0;
        sscanf(chars + 2, "%x", &value);
        return (int)value;
    }
    return atoi(chars);
}

float String::ToFloat() const
{
    const char *chars = std::string::c_str();
    if (*chars == '\0')
        return 0.0f;
    return (float)atof(chars);
}

String &String::ToUpperCase()
{
    int length = Length();
    for (int i = 0; i < length; i++) {
        char c = (*this)[(unsigned int)i];
        if ((unsigned char)(c - 'a') < 26)
            (*this)[(unsigned int)i] = c - 0x20;
    }
    return *this;
}

String &String::ToLowerCase()
{
    int length = Length();
    for (int i = 0; i < length; i++) {
        char c = (*this)[(unsigned int)i];
        if ((unsigned char)(c - 'A') < 26)
            (*this)[(unsigned int)i] = c + 0x20;
    }
    return *this;
}

// 0x326040: upper case, anything outside 0-9 and A-Z becomes '_', runs of '_' shrink to one, then "ID_" in front if it is not there
void String::FormatID()
{
    ToUpperCase();
    for (int i = 0; i < Length(); i++) {
        unsigned char c = (unsigned char)(*this)[(unsigned int)i];
        bool keep = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z');
        if (!keep)
            (*this)[(unsigned int)i] = '_';
    }
    bool previousUnderscore = false;
    for (int i = 0; i < Length(); i++) {
        if ((*this)[(unsigned int)i] == '_') {
            if (previousUnderscore) {
                Delete((unsigned int)i, 1);
                i = -1;
                previousUnderscore = false;
            } else {
                previousUnderscore = true;
            }
        } else {
            previousUnderscore = false;
        }
    }
    if (Find("ID_") != 0)
        Insert(0, "ID_");
}

void String::Printf(const char *format, ...)
{
    char buffer[2048];
    va_list args;
    va_start(args, format);
    vsprintf(buffer, format, args);
    va_end(args);
    copy(buffer);
}

void String::Insert(unsigned int position, const char *text)
{
    insert((size_t)position, text);
}

void String::Delete(unsigned int position)
{
    erase((size_t)position, std::string::npos);
}

void String::Delete(unsigned int position, unsigned int count)
{
    erase((size_t)position, (size_t)count);
}

bool String::RemoveCharacterAt(int index)
{
    int length = Length();
    if (length == 0 || index < 0 || length <= index)
        return false;
    erase((size_t)(long)index, 1);
    return true;
}

int String::RemoveCharacter(char c)
{
    int position = 0;
    int removed = 0;
    while ((position = (int)find(c, (size_t)(long)position)) != -1 && (size_t)(long)position < size()) {
        removed++;
        erase((size_t)(long)position, 1);
    }
    return removed;
}

void String::RemoveLastChar()
{
    int length = (int)size();
    if (length != 0)
        erase((size_t)(length - 1), 1);
}

int String::ReplaceCharacter(char from, char to)
{
    size_t position = 0;
    int replaced = 0;
    while (true) {
        int found = (int)find(from, position);
        position = (size_t)(long)found;
        if (found == -1)
            return replaced;
        if (size() <= (size_t)(long)found)
            break;
        replaced++;
        (*this)[(unsigned int)found] = to;
    }
    return replaced;
}

String String::Substring(unsigned int start, unsigned int end) const
{
    String result;
    if (start < end) {
        size_t length = size();
        if (length < end)
            end = (unsigned int)length;
        result.insert(0, data() + start, (size_t)(end - start));
    }
    return result;
}

} }
