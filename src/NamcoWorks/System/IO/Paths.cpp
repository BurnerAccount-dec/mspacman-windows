#include "NamcoWorks/System/IO/Paths.h"
#include "NamcoWorksApi/Split.h"
#include "NamcoWorksApi/Types/Array.h"
#include <cstring>

namespace NamcoWorks { namespace System { namespace IO {

using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::Array;

// 0x32ab8c: the folder part of a path, without the last '/' or '\'. The first character is only looked at when the path
// is one character long, and a path with no separator after its first character comes back as "", so "/name" gives "".
// A one-character path that is a separator comes back whole.
String Paths::GetLocation(const char *path)
{
    if (path != nullptr) {
        int length = (int)strlen(path);
        if (length != 0) {
            int i = length - 1;
            do {
                if (path[i] == '/' || path[i] == '\\') {
                    if (0 < i)
                        return String(path, (unsigned int)i);
                    return String(path);
                }
                i--;
            } while (0 < i);
        }
    }
    return String("");
}

// 0x32ac1c
String Paths::GetLocation(const String &path)
{
    return GetLocation(path.c_str());
}

// 0x32f498: the part after the last '/' or '\'. A path whose only separator is its first character comes back whole.
String Paths::GetFilename(const String &path)
{
    int i = path.Length() - 1;
    if (i < 0)
        return String();
    for (; i != -1; i--) {
        if (path[(unsigned int)i] == '\\' || path[(unsigned int)i] == '/')
            break;
    }
    if (i == -1)
        i = 0;
    String name(path);
    if (i != 0)
        name.Delete((unsigned int)0, (unsigned int)(i + 1));
    return name;
}

// 0x32fc68: the extension without its dot, "" when there is none
String Paths::GetExtension(const String &path)
{
    int length = path.Length();
    for (int i = length - 1; 0 <= i; i--) {
        if (path[(unsigned int)i] == '.')
            return path.Substring((unsigned int)(i + 1), (unsigned int)path.Length());
    }
    return String("");
}

// 0x333324: cuts the path at its last dot
void Paths::RemoveExtension(String &path)
{
    for (int i = path.Length() - 1; 0 <= i; i--) {
        if (path[(unsigned int)i] == '.') {
            path = path.Substring(0, (unsigned int)i);
            return;
        }
    }
}

// 0x337a40: the extension is appended as given, so it carries its own dot
void Paths::SetExtension(String &path, const String &extension)
{
    RemoveExtension(path);
    path += extension;
}

// 0x3826b8: meant to tell whether the path's extension is one of a ';' separated list, but the game splits the path
// instead of the list, so it compares the extension with the path's own ';' separated parts and the list is not used.
// The game never calls it.
bool Paths::HasExtension(const String &path, const String &extensions)
{
    (void)extensions;
    Array<String> parts;
    NamcoWorksApi::Split(path, ";", parts);
    for (int i = 0; i < parts.Count(); i++) {
        if (GetExtension(path).EqualsNC(parts[i]))
            return true;
    }
    return false;
}

// 0x335638: '\' becomes '/' and a non-empty path gets a trailing '/'
void Paths::NormalizePath(String &path)
{
    if (path.Length() == 0)
        return;
    for (unsigned int i = 0; (int)i < path.Length(); i++) {
        if (path[i] == '\\')
            path[i] = '/';
    }
    if (path.Last() != '/')
        path = path + String("/");
}

// 0x3258cc
void Paths::RemoveDoubleForwardSlashes(String &path)
{
    for (;;) {
        int i = path.Find("//");
        if (i < 0)
            break;
        path.RemoveCharacterAt(i);
    }
}

// 0x337080: the path, normalized, then the name; "//" is collapsed unless the result starts with "http"
String Paths::ConcatNameWithPath(const String &path, const String &name)
{
    String result(path);
    NormalizePath(result);
    result += name;
    if (result.Find("http") != 0)
        RemoveDoubleForwardSlashes(result);
    return result;
}

} } }
