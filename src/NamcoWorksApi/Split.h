// NamcoWorksApi::Split (libfmk.so, arm64): splits at any of the delimiter characters, adding the pieces to the array
// (which is not emptied first). Empty pieces between two delimiters are kept; a delimiter at the very end adds nothing.
#pragma once
#include "NamcoWorksApi/Types/String.h"
#include "NamcoWorksApi/Types/StringUTF8.h"
#include "NamcoWorksApi/Types/Array.h"

namespace NamcoWorksApi {

void Split(const Types::String &text, const char *delimiters, Types::Array<Types::String> &pieces);
void Split(const Types::StringUTF8 &text, const char *delimiters, Types::Array<Types::StringUTF8> &pieces);

}
