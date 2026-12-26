// NamcoWorks::System::IO::Paths
#pragma once
#include "NamcoWorksApi/Types/String.h"

namespace NamcoWorks { namespace System { namespace IO {

class Paths
{
public:
    static NamcoWorksApi::Types::String GetLocation(const char *path);
    static NamcoWorksApi::Types::String GetLocation(const NamcoWorksApi::Types::String &path);
    static NamcoWorksApi::Types::String GetFilename(const NamcoWorksApi::Types::String &path);
    static NamcoWorksApi::Types::String GetExtension(const NamcoWorksApi::Types::String &path);
    static void RemoveExtension(NamcoWorksApi::Types::String &path);
    static void SetExtension(NamcoWorksApi::Types::String &path, const NamcoWorksApi::Types::String &extension);
    static bool HasExtension(const NamcoWorksApi::Types::String &path, const NamcoWorksApi::Types::String &extensions);
    static void NormalizePath(NamcoWorksApi::Types::String &path);
    static void RemoveDoubleForwardSlashes(NamcoWorksApi::Types::String &path);
    static NamcoWorksApi::Types::String ConcatNameWithPath(const NamcoWorksApi::Types::String &path, const NamcoWorksApi::Types::String &name);
};

} } }
