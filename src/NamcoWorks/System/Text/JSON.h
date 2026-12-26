// NamcoWorks::System::JSON (libfmk.so, arm64): reading the game's JSON files. The game wraps the cJSON library; this is a
// reader of its own that gives the same values.
#pragma once
#include <string>
#include <utility>
#include <vector>

namespace NamcoWorks { namespace System { namespace JSON {

class JSONValue
{
public:
    enum Type { TYPE_NULL, TYPE_BOOL, TYPE_NUMBER, TYPE_STRING, TYPE_ARRAY, TYPE_OBJECT };

    Type m_eType;
    double m_fNumber;       // or 1 for true
    std::string m_sString;
    std::vector<std::pair<std::string, JSONValue>> m_Items;     // an array's have no names

    JSONValue();
    // false when it is not JSON; what follows it is ignored. (New: the end is where reading it came to.)
    static bool Parse(const char *text, JSONValue &value, const char **end = nullptr);
    const JSONValue *GetItem(const char *name) const;           // upper and lower case are the same; null for none
    int GetInt(const char *name, int missing) const;
    bool GetBool(const char *name, bool missing) const;         // from the texts "TRUE" and "FALSE"
    std::string GetString(const char *name, const char *missing) const;

private:
    static void SkipSpaces(const char *&text);
    static bool ParseString(const char *&text, std::string &string);
    static bool ParseValue(const char *&text, JSONValue &value);
    static bool ParseItems(const char *&text, JSONValue &value, char end);
};

} } }
