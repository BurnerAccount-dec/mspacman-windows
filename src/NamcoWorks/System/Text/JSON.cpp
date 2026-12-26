// NamcoWorks::System::JSON, for the parts of libfmk.so (arm64) that read JSON. Addresses are Ghidra's (image base
// 0x100000).
#include "NamcoWorks/System/Text/JSON.h"
#include <cstdlib>
#include <cstring>

namespace NamcoWorks { namespace System { namespace JSON {

JSONValue::JSONValue() : m_eType(TYPE_NULL), m_fNumber(0.0)
{
}

bool JSONValue::Parse(const char *text, JSONValue &value, const char **end)
{
    bool parsed = ParseValue(text, value);
    if (end != nullptr)
        *end = text;
    return parsed;
}

void JSONValue::SkipSpaces(const char *&text)
{
    while (*text != 0 && (unsigned char)*text <= ' ')
        text++;
}

// a character given by its number (\u) is kept only when it is a plain one
bool JSONValue::ParseString(const char *&text, std::string &string)
{
    if (*text != '"')
        return false;
    text++;
    while (*text != '"') {
        if (*text == 0)
            return false;
        char character = *text++;
        if (character == '\\') {
            static const char escapes[] = "b\bf\fn\nr\rt\t";
            character = *text++;
            if (character == 0)
                return false;
            const char *escape = strchr(escapes, character);
            if (character == 'u') {
                char digits[5] = {};
                for (int i = 0; i < 4 && *text != 0; i++)
                    digits[i] = *text++;
                long code = strtol(digits, nullptr, 16);
                character = 0 < code && code < 128 ? (char)code : '?';
            } else if (escape != nullptr && (escape - escapes) % 2 == 0) {
                character = escape[1];
            }
        }
        string += character;
    }
    text++;
    return true;
}

// what is between the brackets of an array, or the braces of an object
bool JSONValue::ParseItems(const char *&text, JSONValue &value, char end)
{
    text++;
    SkipSpaces(text);
    if (*text == end) {
        text++;
        return true;
    }
    while (true) {
        value.m_Items.emplace_back();
        std::pair<std::string, JSONValue> &item = value.m_Items.back();
        SkipSpaces(text);
        if (value.m_eType == TYPE_OBJECT) {
            if (!ParseString(text, item.first))
                return false;
            SkipSpaces(text);
            if (*text++ != ':')
                return false;
        }
        if (!ParseValue(text, item.second))
            return false;
        SkipSpaces(text);
        char next = *text;
        if (next != end && next != ',')
            return false;
        text++;
        if (next == end)
            return true;
    }
}

bool JSONValue::ParseValue(const char *&text, JSONValue &value)
{
    SkipSpaces(text);
    static const struct { const char *word; Type type; double number; } words[] = {
        { "null", TYPE_NULL, 0.0 }, { "false", TYPE_BOOL, 0.0 }, { "true", TYPE_BOOL, 1.0 },
    };
    for (const auto &word : words) {
        if (strncmp(text, word.word, strlen(word.word)) == 0) {
            text += strlen(word.word);
            value.m_eType = word.type;
            value.m_fNumber = word.number;
            return true;
        }
    }
    if (*text == '"') {
        value.m_eType = TYPE_STRING;
        return ParseString(text, value.m_sString);
    }
    if (*text == '[' || *text == '{') {
        value.m_eType = *text == '[' ? TYPE_ARRAY : TYPE_OBJECT;
        return ParseItems(text, value, *text == '[' ? ']' : '}');
    }
    if (*text != '-' && (*text < '0' || '9' < *text))
        return false;
    char *end;
    value.m_eType = TYPE_NUMBER;
    value.m_fNumber = strtod(text, &end);
    text = end;
    return true;
}

const JSONValue *JSONValue::GetItem(const char *name) const
{
    auto lower = [](char character) { return 'A' <= character && character <= 'Z' ? (char)(character + 32) : character; };
    for (const auto &item : m_Items) {
        size_t i = 0;
        while (i < item.first.size() && lower(item.first[i]) == lower(name[i]))
            i++;
        if (i == item.first.size() && name[i] == 0)
            return &item.second;
    }
    return nullptr;
}

// JSONClass::GetIntFromJSON in the game
int JSONValue::GetInt(const char *name, int missing) const
{
    const JSONValue *item = GetItem(name);
    return item != nullptr ? (int)item->m_fNumber : missing;
}

// JSONClass::GetBoolFromJSON in the game
bool JSONValue::GetBool(const char *name, bool missing) const
{
    const JSONValue *item = GetItem(name);
    if (item == nullptr || item->m_eType != TYPE_STRING)
        return missing;
    bool yes = item->m_sString == "TRUE" || item->m_sString == "true";
    bool no = item->m_sString == "FALSE" || item->m_sString == "false";
    return yes || (missing && !no);
}

// JSONClass::GetStringFromJSON in the game
std::string JSONValue::GetString(const char *name, const char *missing) const
{
    const JSONValue *item = GetItem(name);
    return item != nullptr && item->m_eType == TYPE_STRING ? item->m_sString : std::string(missing);
}

} } }
