// NamcoWorks::System::IO::FileSystem (0x100 bytes): the search paths files are looked up in, and the files opened so far
#pragma once
#include "NamcoWorks/System/IO/FileDescriptor.h"
#include "NamcoWorksApi/Types/Array.h"
#include "NamcoWorksApi/Types/String.h"

namespace NamcoWorksApi { namespace Streams { class FileStream; class MemStream; } }

namespace NamcoWorks { namespace System { namespace IO {

// One file of a resource in the resource scheme (0xa0 bytes)
struct ResourceFile
{
    NamcoWorksApi::Types::String m_sName;   // 0x00
    NamcoWorksApi::Types::String m_sPath;   // 0x30
    NamcoWorksApi::Types::String m_sExtra;  // 0x60
    int m_nQuality;                         // 0x90: 0 or below are usable; the highest of those is the best
    int m_nParam1;                          // 0x94
    int m_nParam2;                          // 0x98
};

// A resource in the resource scheme, with its files in each quality (0x70 bytes)
struct ResourceEntry
{
    int m_nID;                                          // 0x00
    NamcoWorksApi::Types::String m_sName;               // 0x08
    int m_eType;                                        // 0x38: FileType_t
    NamcoWorksApi::Types::Array<ResourceFile> m_Files;  // 0x40
};

// The library has no definition for it; GetFullFileListFromDisk only ever empties the list
struct FileSystemEntry
{
};

// The value GetTimeStamp returns; the game only sets and reads its time
struct FileTimeStamp
{
    unsigned char m_Unused[0x20];
    unsigned long long m_nTime;     // 0x20
};

class FileSystem
{
public:
    NamcoWorksApi::Types::String m_sResourcesPath;                  // 0x00: "assets", the .apk's folder
    NamcoWorksApi::Types::String m_sDownloadPath;                   // 0x30: the internal (save) folder
    bool m_bSingleDirForBothOrientations;                           // 0x60
    NamcoWorksApi::Types::Array<NamcoWorksApi::Types::String> m_SearchPaths;   // 0x68
    NamcoWorksApi::Types::Array<FileDescriptor> m_OpenedFiles;      // 0x98
    int m_nResourceSchemeCount;                                     // 0xc8: never set above 0
    bool m_bNoFileFilter;                                           // 0xcc
    NamcoWorksApi::Types::Array<ResourceEntry> m_ResourceScheme;    // 0xd0: nothing in the game fills it

    FileSystem();
    ~FileSystem();

    void SetupFolders();
    void addRedirectionPaths();
    void addCustomRedirectionPath(int width, int height);
    void AddSearchPath(const NamcoWorksApi::Types::String &path, bool first);
    NamcoWorksApi::Types::Array<NamcoWorksApi::Types::String> &GetSearchPaths();
    NamcoWorksApi::Types::String GetResourcesSearchPath();
    NamcoWorksApi::Types::String GetDownloadPath();
    bool GetSingleDirForBothOrientations();
    void SetNoFileFilter(bool value);
    NamcoWorksApi::Types::String GetRealPath(NamcoWorksApi::Types::String &path);

    void LocateFile(FileDescriptor &file);
    void LocateFileOnDisk(FileDescriptor &file);
    bool IsFileLocationValid(FileDescriptor &file);
    bool IsFileLocationValid(FileDescriptor &file, NamcoWorksApi::Types::String &searchPath);
    FileTimeStamp GetTimeStamp(FileDescriptor &file);

    NamcoWorksApi::Streams::FileStream *GetStream(FileDescriptor &file);
    NamcoWorksApi::Streams::MemStream *GetMemStream(FileDescriptor &file);
    NamcoWorksApi::Streams::FileStream *OpenFile(FileDescriptor &file, bool onDisk);
    NamcoWorksApi::Streams::MemStream *OpenFileAsMemStream(FileDescriptor &file, bool locate);
    void CloseFile(FileDescriptor &file, bool remove);
    NamcoWorksApi::Streams::FileStream *CreateFile(FileDescriptor &file);
    void CreateFolder(FileDescriptor &file);
    bool FileExists(FileDescriptor &file, bool onDisk);
    bool FileExists(char *path, bool onDisk);
    bool FolderExists(FileDescriptor &file, bool onDisk);
    bool FolderExists(char *path, bool onDisk);

    void GetFileList(NamcoWorksApi::Types::Array<FileDescriptor> &files);
    void GetOpenedFileList(NamcoWorksApi::Types::Array<FileDescriptor> &files);
    void GetChangedFiles(NamcoWorksApi::Types::Array<FileDescriptor> &files);
    void GetFileListFromDisk(NamcoWorksApi::Types::Array<FileDescriptor> &files, const char *path, const char *filter, bool recursive);
    void GetFullFileListFromDisk(NamcoWorksApi::Types::String path, NamcoWorksApi::Types::Array<FileSystemEntry> &entries);
    void AppendFileListFromDisk(NamcoWorksApi::Types::String path, FileSystemEntry *parent, NamcoWorksApi::Types::Array<FileSystemEntry> &entries);

    int DetermineBestAvailableQuality(int entry, int unused);
    bool GetResourceParamsByIdentifier(int id, int &param1, int &param2);
};

} } }
