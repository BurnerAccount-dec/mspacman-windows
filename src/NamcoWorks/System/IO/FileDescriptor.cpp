#include "NamcoWorks/System/IO/FileDescriptor.h"
#include "NamcoWorks/System/IO/FileSystem.h"
#include "NamcoWorks/System/IO/Paths.h"
#include "NamcoWorks/System/Resources/ResourceManager.h"
#include "NamcoWorksApi/Streams/Stream.h"
#include "Platform/Log.h"

namespace NamcoWorks { namespace System { namespace IO {

using NamcoWorksApi::Types::String;
using NamcoWorksApi::Streams::FileStream;
using Resources::ResourceManager;

// 0x324fbc
FileDescriptor::FileDescriptor()
{
    for (int i = 0; i < 8; i++)
        m_nReserved[i] = 0;
    m_nTimeStamp = 0;
    m_bValidityChecked = false;
    m_nParam1 = -1;
    m_nParam2 = -1;
    m_eStorage = FILE_STORAGE_UNKNOWN;
    m_eType = FILE_TYPE_UNKNOWN;
    m_bValid = false;   // not set by the game; IsValid always sets it before reading it
}

// 0x332ddc
FileDescriptor::FileDescriptor(const FileDescriptor &other)
{
    for (int i = 0; i < 8; i++)
        m_nReserved[i] = 0;
    m_nTimeStamp = 0;
    Copy(other);
}

// 0x335ab4: the only constructor that detects the type from the extension
FileDescriptor::FileDescriptor(const char *path)
{
    for (int i = 0; i < 8; i++)
        m_nReserved[i] = 0;
    m_nTimeStamp = 0;
    m_eStorage = FILE_STORAGE_UNKNOWN;  // left unset by the game
    m_bValid = false;
    Init(path);
    AutodetectType();
}

// 0x33586c
FileDescriptor::FileDescriptor(const char *path, const FileType_t &type)
{
    for (int i = 0; i < 8; i++)
        m_nReserved[i] = 0;
    m_nTimeStamp = 0;
    m_eStorage = FILE_STORAGE_UNKNOWN;
    m_bValid = false;
    Init(path);
    m_eType = type;
}

// 0x335930
FileDescriptor::FileDescriptor(const String &path)
{
    for (int i = 0; i < 8; i++)
        m_nReserved[i] = 0;
    m_nTimeStamp = 0;
    m_eStorage = FILE_STORAGE_UNKNOWN;
    m_bValid = false;
    Init(path.c_str());
}

// 0x3359e8
FileDescriptor::FileDescriptor(const String &path, const FileType_t &type)
{
    for (int i = 0; i < 8; i++)
        m_nReserved[i] = 0;
    m_nTimeStamp = 0;
    m_eStorage = FILE_STORAGE_UNKNOWN;
    m_bValid = false;
    Init(path.c_str());
    m_eType = type;
}

// 0x31f984
FileDescriptor::~FileDescriptor()
{
}

// 0x332e8c
FileDescriptor &FileDescriptor::operator=(const FileDescriptor &other)
{
    if (this != &other)
        Copy(other);
    return *this;
}

// 0x2ff0e0
bool FileDescriptor::operator==(const FileDescriptor &other) const
{
    return other.m_sLocation.EqualsNC(m_sLocation) && other.m_sFileName.EqualsNC(m_sFileName);
}

// 0x335754: splits the path into folder and name; the storage stays as it was
void FileDescriptor::Init(const char *path)
{
    m_sLocation = Paths::GetLocation(path);
    Paths::NormalizePath(m_sLocation);
    m_sFileName = Paths::GetFilename(String(path));
    m_bValidityChecked = false;
    m_nParam1 = -1;
    m_nParam2 = -1;
    m_eType = FILE_TYPE_UNKNOWN;
}

// 0x332d4c
void FileDescriptor::Copy(const FileDescriptor &other)
{
    m_eType = other.m_eType;
    m_sFileName = other.m_sFileName;
    m_sLocation = other.m_sLocation;
    m_sSearchPath = other.m_sSearchPath;
    m_eStorage = other.m_eStorage;
    for (int i = 0; i < 8; i++)
        m_nReserved[i] = other.m_nReserved[i];
    m_nTimeStamp = other.m_nTimeStamp;
    m_nParam1 = other.m_nParam1;
    m_nParam2 = other.m_nParam2;
    m_bValid = other.m_bValid;
    m_bValidityChecked = other.m_bValidityChecked;
}

// 0x32fd48: an unknown extension leaves the type as it was
void FileDescriptor::AutodetectType()
{
    String extension = Paths::GetExtension(m_sFileName);
    extension.ToLowerCase();
    if (extension.Equals("jpg") || extension.Equals("bmp") || extension.Equals("psd") || extension.Equals("tga") ||
        extension.Equals("png"))
        m_eType = FILE_TYPE_IMAGE;
    else if (extension.Equals("pod"))
        m_eType = FILE_TYPE_POD;
    else if (extension.Equals("md3"))
        m_eType = FILE_TYPE_MD3;
    else if (extension.Equals("mmg"))
        m_eType = FILE_TYPE_MMG;
    if (extension.Equals("grf"))
        m_eType = FILE_TYPE_GRF;
}

// 0x2ff090: same name and folder, ignoring case
bool FileDescriptor::SameAs(const FileDescriptor &other) const
{
    return other.m_sLocation.EqualsNC(m_sLocation) && other.m_sFileName.EqualsNC(m_sFileName);
}

// 0x337100: search path / folder / name
String FileDescriptor::GetFullPath() const
{
    return Paths::ConcatNameWithPath(m_sSearchPath, Paths::ConcatNameWithPath(m_sLocation, m_sFileName));
}

// 0x337284: worked out once, through the resource manager's file system: the file is valid when it has a size or is a
// folder. Without a resource manager a named file stays invalid, and is looked at again on the next call.
bool FileDescriptor::IsValid()
{
    if (m_bValidityChecked)
        return m_bValid;
    m_bValidityChecked = true;
    m_bValid = false;
    if (m_sFileName.Length() == 0)
        return false;
    if (ResourceManager::m_pKernelModuleInst != nullptr) {
        FileSystem *fileSystem = ResourceManager::m_pKernelModuleInst->GetFileSystem();
        FileStream *stream = fileSystem->GetStream(*this);
        bool valid;
        if (stream == nullptr) {
            _nwKrnOutPrintfI("Res Manager file: %s \n", "not found");
            valid = false;
        } else {
            valid = true;
            if (stream->Size() < 0)
                valid = stream->IsFolder();
        }
        m_bValid = valid;
        if (stream != nullptr)
            delete stream;
    }
    return m_bValid;
}

// 0x3d0704: whether the file's full path is a folder, looked up again through FolderExists
bool FileDescriptor::IsFolder()
{
    ResourceManager *manager = ResourceManager::m_pKernelModuleInst;
    if (manager != nullptr) {
        FileStream *stream = manager->GetFileSystem()->GetStream(*this);
        if (stream != nullptr) {
            bool folder = manager->GetFileSystem()->FolderExists(stream->GetFileName(), true);
            delete stream;
            return folder;
        }
    }
    return false;
}

} } }
