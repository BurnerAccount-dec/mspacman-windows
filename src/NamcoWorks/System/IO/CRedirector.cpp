#include "NamcoWorks/System/IO/CRedirector.h"
#include "NamcoWorks/System/IO/FileDescriptor.h"
#include "NamcoWorks/System/IO/FileSystem.h"
#include "NamcoWorks/System/IO/Paths.h"
#include "NamcoWorksApi/Streams/Stream.h"
#include "Platform/Log.h"
#include <cstdio>

namespace NamcoWorks { namespace System { namespace IO {

using NamcoWorksApi::Types::String;
using NamcoWorksApi::Streams::Stream;
using NamcoWorksApi::Streams::FileStream;

// 0x3da020
CRedirector::~CRedirector()
{
    m_Nodes.Clear();
}

// 0x3da0c4: never returns null, as buildRedirector always succeeds
CRedirector *CRedirector::_BuildRedirector(int width, int height, FileSystem *fileSystem)
{
    CRedirector *redirector = new CRedirector();
    redirector->m_pFileSystem = fileSystem;
    bool bothOrientations = fileSystem->GetSingleDirForBothOrientations();
    if (!redirector->buildRedirector(width, height, bothOrientations)) {
        delete redirector;
        return nullptr;
    }
    return redirector;
}

// 0x3d9bfc: adds "/WxH" and follows the size's "WxH/x.conf". With both orientations it also adds "/HxW", but reads the
// same "WxH/x.conf" again for it. A size seen before ends the chain; the result is always true.
bool CRedirector::buildRedirector(int width, int height, bool bothOrientations)
{
    String path;
    if (pushRedir(width, height)) {
        addResRedir(width, height);
        path.Printf("%ux%u", width, height);
        path = Paths::ConcatNameWithPath(path, String("x.conf"));
        addRedirectionFromFile(&path, bothOrientations);
        if (bothOrientations) {
            addResRedir(height, width);
            path.Printf("%ux%u", width, height);
            path = Paths::ConcatNameWithPath(path, String("x.conf"));
            addRedirectionFromFile(&path, true);
        }
    }
    return true;
}

// 0x37aaf8: false when the size was seen before
bool CRedirector::pushRedir(int width, int height)
{
    for (int i = 0; i < m_Sizes.m_nCount; i++) {
        if (m_Sizes[i].m_nHeight == height && m_Sizes[i].m_nWidth == width) {
            _nwKrnOutPrintfI("Failed to add %u %u\n", width, height);
            return false;
        }
    }
    CRedirWH size;
    size.m_nWidth = width;
    size.m_nHeight = height;
    m_Sizes.Add(size);
    return true;
}

// 0x3d9ab8
void CRedirector::addResRedir(int width, int height)
{
    CRedirectorNode node;
    m_Nodes.Add(node);
    m_Nodes[m_Nodes.m_nCount - 1].m_sPath.Printf("/%ux%u", width, height);
}

// 0x3d9de8: the first line of the file, through the search paths; false when there is no usable "RedirMissing=" line
bool CRedirector::addRedirectionFromFile(String *path, bool bothOrientations)
{
    FileDescriptor file(*path);
    FileStream *stream = m_pFileSystem->OpenFile(file, true);
    if (stream == nullptr)
        return false;
    bool result = false;
    if (stream->Open(Stream::OPEN_READ)) {
        char line[128];
        unsigned int length = (unsigned int)stream->ReadLineCRLF(line, sizeof(line));
        if (length < 0x7f) {
            unsigned int width, height;
            if (sscanf(line, "RedirMissing=%ux%u", &width, &height) == 2)
                result = buildRedirector((int)width, (int)height, bothOrientations);
        }
        stream->Close();
    }
    delete stream;
    return result;
}

// 0x3d0790: each size folder that exists in the internal folder, then each one in the resources folder, then "generic"
// in both. The resources-folder check goes to disk rather than the .apk (the storage is never set), so only folders
// in the internal folder are found.
void CRedirector::EnumRedirections(FileSystem *fileSystem)
{
    CRedirectorNode *node = nullptr;
    if (m_Nodes.m_nCount != 0)
        node = &m_Nodes[0];
    for (int i = 0; i < m_Nodes.m_nCount; i++, node++) {
        FileDescriptor folder(node->m_sPath);
        folder.m_sSearchPath = fileSystem->GetDownloadPath();
        if (fileSystem->FolderExists(folder, false))
            fileSystem->AddSearchPath(folder.GetFullPath(), false);
        folder = FileDescriptor(node->m_sPath);
        folder.m_sSearchPath = fileSystem->GetResourcesSearchPath();
        if (fileSystem->FolderExists(folder, false))
            fileSystem->AddSearchPath(folder.GetFullPath(), false);
    }
    fileSystem->AddSearchPath(Paths::ConcatNameWithPath(fileSystem->GetDownloadPath(), String("generic")), false);
    fileSystem->AddSearchPath(Paths::ConcatNameWithPath(fileSystem->GetResourcesSearchPath(), String("generic")), false);
}

} } }
