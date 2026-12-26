// NamcoWorks::System::IO::CRedirector (0x68 bytes): the screen-size folders ("/480x320") to add as search paths.
// A folder's "x.conf" can name another size to fall back on with a first line "RedirMissing=WxH".
#pragma once
#include "NamcoWorksApi/Types/Array.h"
#include "NamcoWorksApi/Types/String.h"

namespace NamcoWorks { namespace System { namespace IO {

class FileSystem;

class CRedirector
{
public:
    struct CRedirectorNode
    {
        NamcoWorksApi::Types::String m_sPath;   // "/WxH"
        bool operator==(const CRedirectorNode &other) const { return m_sPath == other.m_sPath; }
    };
    struct CRedirWH
    {
        int m_nWidth;
        int m_nHeight;
        bool operator==(const CRedirWH &other) const { return m_nWidth == other.m_nWidth && m_nHeight == other.m_nHeight; }
    };

    NamcoWorksApi::Types::Array<CRedirectorNode> m_Nodes;   // 0x00
    NamcoWorksApi::Types::Array<CRedirWH> m_Sizes;          // 0x30: the sizes seen so far, so a loop of fallbacks ends
    FileSystem *m_pFileSystem;                              // 0x60

    ~CRedirector();
    static CRedirector *_BuildRedirector(int width, int height, FileSystem *fileSystem);
    bool buildRedirector(int width, int height, bool bothOrientations);
    bool pushRedir(int width, int height);
    void addResRedir(int width, int height);
    bool addRedirectionFromFile(NamcoWorksApi::Types::String *path, bool bothOrientations);
    void EnumRedirections(FileSystem *fileSystem);
};

} } }
