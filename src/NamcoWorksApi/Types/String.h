// NamcoWorksApi::Types::String
// An 8-bit string built on std::string, as in libfmk.so (arm64): the class adds no members to std::string.
#pragma once
#include <string>

namespace NamcoWorksApi { namespace Types {

class String : public std::string
{
public:
    String();
    String(const String &other);
    String(const char *text);
    String(const char *text, unsigned int count);
    String(const char *first, const char *second);
    String(int value);
    String(long value);
    String(unsigned long long value);
    String(const float &value);
    String(const double &value);
    ~String();

    int Length() const;
    bool IsEmpty() const;
    const char *c_str() const;
    void clear();
    void copy(const char *text);
    void SetLength(int length);

    char &operator[](unsigned int index);
    const char &operator[](unsigned int index) const;
    char CharAt(int index);
    char First();
    char Last();

    String &operator=(const char *text);
    String &operator=(const String &other);
    String &operator+=(const String &other);
    String operator+(const String &other) const;
    String operator+(int value) const;
    bool operator==(const char *text) const;
    bool operator==(const String &other) const;
    bool operator!=(const String &other) const;
    bool operator<(const String &other) const;

    bool Equals(const char *text) const;
    bool Equals(const String &other) const;
    bool EqualsNC(const char *text) const;
    bool EqualsNC(const String &other) const;
    int Compare(const String &other);
    int CompareFirst(const char *text, int count) const;
    int CompareFirstNoCase(const char *text, int count) const;

    int Find(char c, unsigned long start) const;
    int Find(const char *text) const;
    int Find(const String &text) const;
    int FindNoCase(const char *text) const;
    int RFind(const char *text, int start) const;
    bool Contains(const char *text) const;

    int ToInt() const;
    float ToFloat() const;
    String &ToUpperCase();
    String &ToLowerCase();
    void FormatID();
    void Printf(const char *format, ...);

    void Insert(unsigned int position, const char *text);
    void Delete(unsigned int position);
    void Delete(unsigned int position, unsigned int count);
    bool RemoveCharacterAt(int index);
    int RemoveCharacter(char c);
    void RemoveLastChar();
    int ReplaceCharacter(char from, char to);
    String Substring(unsigned int start, unsigned int end) const;
};

} }
