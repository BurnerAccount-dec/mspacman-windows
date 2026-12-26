#include "NamcoWorks/System/IO/FileSystem.h"
#include "NamcoWorks/System/IO/CRedirector.h"
#include "NamcoWorks/System/IO/Paths.h"
#include "NamcoWorks/System/Configuration/DeviceProfile.h"
#include "NamcoWorksApi/Streams/Stream.h"
#include "Platform/JavaBridge.h"
#include "Platform/Log.h"
#include <cstdlib>
#include <sys/stat.h>

namespace NamcoWorks { namespace System { namespace IO {

using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::Array;
using NamcoWorksApi::Streams::Stream;
using NamcoWorksApi::Streams::FileStream;
using NamcoWorksApi::Streams::ZipFileStream;
using NamcoWorksApi::Streams::DiskFileStream;
using NamcoWorksApi::Streams::MemStream;

// 0x42f580
FileSystem::FileSystem()
{
    m_bNoFileFilter = false;
    m_ResourceScheme = Array<ResourceEntry>();
    m_nResourceSchemeCount = 0;
    m_bSingleDirForBothOrientations = false;    // left unset by the game until SetupFolders
}

// 0x42f6a0
FileSystem::~FileSystem()
{
    m_OpenedFiles.Clear();
    m_SearchPaths.Clear();
    m_ResourceScheme.Clear();
}

// 0x3da1e0: the internal folder and the .apk's "assets" come first, then the folders for the screen size and "generic"
// in each, then the .apk's framework folders
void FileSystem::SetupFolders()
{
    m_SearchPaths.Clear();
    _nwKrnOutPrintfI("FileSystem: %s\n", "before GetDownloadPath");
    char *internalPath = JavaCallback_GetInternalPath();
    _nwKrnOutPrintfI("FileSystem: %s\n", "after GetDownloadPath");
    m_sDownloadPath = internalPath;
    m_sResourcesPath = "assets";
    if (internalPath != nullptr)
        free(internalPath);     // the game used operator delete on the bridge's malloc'd copy
    AddSearchPath(m_sDownloadPath, false);
    AddSearchPath(m_sResourcesPath, false);
    m_bSingleDirForBothOrientations = false;
    addRedirectionPaths();
    AddSearchPath(Paths::ConcatNameWithPath(m_sResourcesPath, String("framework_critical")), false);
    AddSearchPath(Paths::ConcatNameWithPath(m_sResourcesPath, String("framework_editor")), false);
}

// 0x3da174: the folders for the screen size the device profile gives
void FileSystem::addRedirectionPaths()
{
    CRedirector *redirector = CRedirector::_BuildRedirector(Configuration::DeviceProfile::m_nScreenWidth,
                                                            Configuration::DeviceProfile::m_nScreenHeight, this);
    if (redirector != nullptr) {
        redirector->EnumRedirections(this);
        delete redirector;
    }
}

// 0x3da3a0
void FileSystem::addCustomRedirectionPath(int width, int height)
{
    CRedirector *redirector = CRedirector::_BuildRedirector(width, height, this);
    if (redirector != nullptr) {
        redirector->EnumRedirections(this);
        delete redirector;
    }
}

// 0x3a034c: a path already in the list is not added again; "first" puts it in front of the others
void FileSystem::AddSearchPath(const String &path, bool first)
{
    if (m_SearchPaths.Find(path) != -1)
        return;
    if (!first) {
        m_SearchPaths.Add(path);
        return;
    }
    String *items;
    if (m_SearchPaths.m_nCount < 0) {
        m_SearchPaths.Resize(1);
        items = &m_SearchPaths[0];
    } else {
        items = nullptr;
        m_SearchPaths.Resize((unsigned int)(m_SearchPaths.m_nCount + 1));
        if (m_SearchPaths.m_nCount != 0)
            items = &m_SearchPaths[0];
        for (int i = m_SearchPaths.m_nCount - 1; 0 < i; i--)
            items[i] = items[i - 1];
    }
    *items = path;
}

// 0x2ff204
Array<String> &FileSystem::GetSearchPaths()
{
    return m_SearchPaths;
}

// 0x32f37c
String FileSystem::GetResourcesSearchPath()
{
    return m_sResourcesPath;
}

// 0x32f3a8
String FileSystem::GetDownloadPath()
{
    return m_sDownloadPath;
}

// 0x2ff0e4
bool FileSystem::GetSingleDirForBothOrientations()
{
    return m_bSingleDirForBothOrientations;
}

// 0x2ff1fc
void FileSystem::SetNoFileFilter(bool value)
{
    m_bNoFileFilter = value;
}

// 0x32f3d4: takes out each "folder/.." in place and returns the result. A ".." with no separator at least two
// characters before it is never taken out, and the game loops on it forever. The game never calls it.
String FileSystem::GetRealPath(String &path)
{
    while (path.Contains("..")) {
        int dots = path.Find("..");
        for (int i = dots - 2; 0 < i; i--) {
            if (path[(unsigned int)i] == '\\' || path[(unsigned int)i] == '/') {
                path.Delete((unsigned int)i, (unsigned int)(dots - i + 2));
                break;
            }
        }
    }
    return String(path);
}

// 0x332ec4: takes the search path and storage of the same file in the list of opened files
void FileSystem::LocateFile(FileDescriptor &file)
{
    for (int i = 0; i < m_OpenedFiles.m_nCount; i++) {
        if (m_OpenedFiles[i].SameAs(file)) {
            file.Copy(m_OpenedFiles[i]);
            return;
        }
    }
}

// 0x3377bc: the first search path the file is valid in
void FileSystem::LocateFileOnDisk(FileDescriptor &file)
{
    for (int i = 0; i < m_SearchPaths.m_nCount; i++) {
        if (IsFileLocationValid(file, m_SearchPaths[i]))
            return;
    }
}

// 0x337928
bool FileSystem::IsFileLocationValid(FileDescriptor &file)
{
    return IsFileLocationValid(file, file.m_sSearchPath);
}

// 0x33762c: tries the file in a search path; a path under the resources folder is in the .apk, anything else on disk.
// On success the file takes the search path, storage and time stamp.
bool FileSystem::IsFileLocationValid(FileDescriptor &file, String &searchPath)
{
    FileDescriptor candidate(file);
    candidate.m_bValidityChecked = false;
    candidate.m_sSearchPath = searchPath;
    Paths::NormalizePath(candidate.m_sSearchPath);
    candidate.m_eStorage = FILE_STORAGE_DISK;
    String fullPath = Paths::ConcatNameWithPath(Paths::ConcatNameWithPath(searchPath, candidate.m_sLocation), candidate.m_sFileName);
    if (searchPath.Find(m_sResourcesPath.c_str()) == 0)
        candidate.m_eStorage = FILE_STORAGE_APK;
    if (candidate.m_eStorage == FILE_STORAGE_APK) {
        candidate.m_nTimeStamp = 0;
    } else {
        struct stat info;
        if (stat(fullPath.c_str(), &info) != -1)
            candidate.m_nTimeStamp = (unsigned long long)info.st_mtime;
    }
    bool valid = candidate.IsValid();
    if (valid)
        file = candidate;
    return valid;
}

// 0x33781c: the modification time of the file where it is found on disk now; 0 in the .apk or when missing
FileTimeStamp FileSystem::GetTimeStamp(FileDescriptor &file)
{
    FileTimeStamp result = FileTimeStamp();
    if (file.m_sFileName.Length() == 0) {
        result.m_nTime = 0;
        return result;
    }
    FileDescriptor located(file);
    LocateFileOnDisk(located);
    String fullPath = located.GetFullPath();
    struct stat info;
    if (located.m_eStorage != FILE_STORAGE_APK && stat(fullPath.c_str(), &info) != -1)
        result.m_nTime = (unsigned long long)info.st_mtime;
    else
        result.m_nTime = 0;
    return result;
}

// 0x337198: a new, unopened stream on the file's full path
FileStream *FileSystem::GetStream(FileDescriptor &file)
{
    String fullPath = file.GetFullPath();
    if (file.m_eStorage == FILE_STORAGE_APK)
        return new ZipFileStream(fullPath.c_str());
    return new DiskFileStream(fullPath.c_str());
}

// 0x3373b8: the whole file, read into a new memory stream that owns a copy of it; null for an empty or missing file
MemStream *FileSystem::GetMemStream(FileDescriptor &file)
{
    FileStream *stream = GetStream(file);
    int size = stream->Size();
    if (size < 1) {
        delete stream;
        return nullptr;
    }
    unsigned char *buffer = new unsigned char[size];
    stream->Open(Stream::OPEN_READ);
    stream->ReadBuffer(buffer, size);
    stream->Close();
    delete stream;
    MemStream *memory = new MemStream();
    memory->Open(Stream::OPEN_READWRITE);
    memory->WriteBuffer(buffer, size);
    memory->Close();
    delete[] buffer;    // the game freed it with operator delete instead of delete[]
    return memory;
}

// 0x3cf3f0: finds the file (through the search paths, or else among the files opened before), remembers it as
// opened and returns an unopened stream on it
FileStream *FileSystem::OpenFile(FileDescriptor &file, bool onDisk)
{
    if (onDisk)
        LocateFileOnDisk(file);
    else
        LocateFile(file);
    if (file.IsValid()) {
        if (!m_OpenedFiles.Contains(file))
            m_OpenedFiles.Add(file);
        return GetStream(file);
    }
    _nwKrnOutPrintfI("WARNING! OpenFile - Res Manager file not valid: %s \n", file.m_sFileName.c_str());
    return nullptr;
}

// 0x3d1690: like OpenFile, but only looks among the files opened before, and reads the file into memory
MemStream *FileSystem::OpenFileAsMemStream(FileDescriptor &file, bool locate)
{
    if (locate)
        LocateFile(file);
    if (file.IsValid()) {
        if (!m_OpenedFiles.Contains(file))
            m_OpenedFiles.Add(file);
        return GetMemStream(file);
    }
    _nwKrnOutPrintfI("WARNING! Res Manager file not valid\n");
    return nullptr;
}

// 0x3d9354: with "remove", the file is taken off the list of opened files; otherwise nothing happens
void FileSystem::CloseFile(FileDescriptor &file, bool remove)
{
    if (!remove)
        return;
    for (int i = 0; i < m_OpenedFiles.m_nCount; i++) {
        if (m_OpenedFiles[i].SameAs(file)) {
            m_OpenedFiles.RemoveAt(i, 1);
            return;
        }
    }
}

// 0x337350: an empty file in the internal folder; the stream is returned closed
FileStream *FileSystem::CreateFile(FileDescriptor &file)
{
    file.m_sSearchPath = m_sDownloadPath;
    file.m_eStorage = FILE_STORAGE_DISK;
    FileStream *stream = GetStream(file);
    stream->Open(Stream::OPEN_WRITE);
    stream->Close();
    return stream;
}

// 0x3374d4: a folder named after the file, made directly in the internal folder (the file's own folder is only
// logged). The game never deletes the stream it makes for this.
void FileSystem::CreateFolder(FileDescriptor &file)
{
    FileStream *stream = GetStream(file);
    _nwKrnOutPrintfI("CreateFolder(%s / %s)\n", m_sDownloadPath.c_str(),
                     Paths::ConcatNameWithPath(String(file.m_sLocation.c_str()), String(file.m_sFileName.c_str())).c_str());
    stream->CreateFolder(m_sDownloadPath.c_str(), file.m_sFileName.c_str());
}

// 0x3cf490: found, and not a folder (folders have size -2)
bool FileSystem::FileExists(FileDescriptor &file, bool onDisk)
{
    FileStream *stream = OpenFile(file, onDisk);
    if (stream == nullptr)
        return false;
    bool exists = 0 <= stream->Size();
    delete stream;
    return exists;
}

// 0x3cf740
bool FileSystem::FileExists(char *path, bool onDisk)
{
    FileDescriptor file(path);
    return FileExists(file, onDisk);
}

// 0x3d061c
bool FileSystem::FolderExists(FileDescriptor &file, bool onDisk)
{
    FileStream *stream = OpenFile(file, onDisk);
    if (stream == nullptr)
        return false;
    bool exists = stream->Size() == -2;
    delete stream;
    return exists;
}

// 0x3d0670
bool FileSystem::FolderExists(char *path, bool onDisk)
{
    FileDescriptor file(path);
    return FolderExists(file, onDisk);
}

// 0x3d8e5c: every file of the resource scheme
void FileSystem::GetFileList(Array<FileDescriptor> &files)
{
    files.Clear();
    for (int i = 0; i < m_ResourceScheme.m_nCount; i++) {
        ResourceEntry &entry = m_ResourceScheme[i];
        for (int j = 0; j < entry.m_Files.m_nCount; j++) {
            FileType_t type = (FileType_t)entry.m_eType;
            files.Add(FileDescriptor(entry.m_Files[j].m_sPath, type));
        }
    }
}

// 0x3d9300
void FileSystem::GetOpenedFileList(Array<FileDescriptor> &files)
{
    files.Resize(0);
    files.m_Items = m_OpenedFiles.m_Items;
    files.m_nCount = m_OpenedFiles.m_nCount;
}

// 0x3d9500: the opened files whose file on disk is newer than when they were found
void FileSystem::GetChangedFiles(Array<FileDescriptor> &files)
{
    files.Resize(0);
    for (int i = 0; i < m_OpenedFiles.m_nCount; i++) {
        FileTimeStamp stamp = GetTimeStamp(m_OpenedFiles[i]);
        if (m_OpenedFiles[i].m_nTimeStamp < stamp.m_nTime)
            files.Add(m_OpenedFiles[i]);
    }
}

// 0x3d9348: the game only empties the list
void FileSystem::GetFileListFromDisk(Array<FileDescriptor> &files, const char *, const char *, bool)
{
    files.Resize(0);
}

// 0x42bb78
void FileSystem::GetFullFileListFromDisk(String path, Array<FileSystemEntry> &entries)
{
    entries.Resize(0);
    AppendFileListFromDisk(String(path), nullptr, entries);
}

// 0x2ff1f8: empty in the game
void FileSystem::AppendFileListFromDisk(String, FileSystemEntry *, Array<FileSystemEntry> &)
{
}

// 0x2ff0ec: of an entry's files, the last one with the highest quality that is 0 or below (the first file when none is)
int FileSystem::DetermineBestAvailableQuality(int entry, int)
{
    ResourceEntry &resource = m_ResourceScheme[entry];
    int best = 0;
    for (int i = 0; i < resource.m_Files.m_nCount; i++) {
        int quality = resource.m_Files[i].m_nQuality;
        if (quality <= 0 && resource.m_Files[best].m_nQuality <= quality)
            best = i;
    }
    return best;
}

// 0x2ff144: the two values of the best file of the resource with this ID
bool FileSystem::GetResourceParamsByIdentifier(int id, int &param1, int &param2)
{
    int i = 0;
    for (;;) {
        if (m_nResourceSchemeCount <= i)
            return false;
        if (m_ResourceScheme[i].m_nID == id)
            break;
        i++;
    }
    int best = DetermineBestAvailableQuality(i, 0);
    param1 = m_ResourceScheme[i].m_Files[best].m_nParam1;
    param2 = m_ResourceScheme[i].m_Files[best].m_nParam2;
    return true;
}

} } }
