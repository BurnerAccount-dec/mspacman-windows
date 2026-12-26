// NamcoWorks::System::IO::FileDescriptor: a file by name, folder and the search path it was found in (0xd0 bytes)
#pragma once
#include "NamcoWorksApi/Types/String.h"

namespace NamcoWorks { namespace System { namespace IO {

// The kind of a file. AutodetectType knows these from the extension:
// 1 jpg/bmp/psd/tga/png, 3 mmg, 6 pod, 11 grf, 13 md3. The game also passes 0, 4, 7 (text and data files), 8, 10, 12,
// 15 (a TrueType face) and 16 (a .fnt font).
enum FileType_t {
    FILE_TYPE_UNKNOWN = -1,
    FILE_TYPE_RAW = 0,
    FILE_TYPE_IMAGE = 1,
    FILE_TYPE_MMG = 3,
    FILE_TYPE_POD = 6,
    FILE_TYPE_TEXT = 7,     // read as the raw ones are
    FILE_TYPE_GRF = 11,
    FILE_TYPE_MD3 = 13,
    FILE_TYPE_TTF = 15,
    FILE_TYPE_FNT = 16
};

// Where a file is kept, set when a search path is chosen for it
enum FileStorage_t {
    FILE_STORAGE_UNKNOWN = -1,
    FILE_STORAGE_DISK = 0,  // a DiskFileStream on its full path
    FILE_STORAGE_APK = 1    // a ZipFileStream inside the .apk (search paths under "assets")
};

class FileDescriptor
{
public:
    bool m_bValid;                          // 0x00: set by IsValid
    bool m_bValidityChecked;                // 0x01
    int m_eType;                            // 0x04: FileType_t
    NamcoWorksApi::Types::String m_sFileName;   // 0x08
    NamcoWorksApi::Types::String m_sLocation;   // 0x38: folder within the search path, normalized ("" or ending in '/')
    NamcoWorksApi::Types::String m_sSearchPath; // 0x68
    int m_eStorage;                         // 0x98: FileStorage_t
    int m_nReserved[8];                     // 0xa0: zeroed and copied; nothing ported so far reads them
    unsigned long long m_nTimeStamp;        // 0xc0: modification time (0 for files in the .apk)
    int m_nParam1;                          // 0xc8: two values an importer can fill in (ResourceItem::Import)
    int m_nParam2;                          // 0xcc

    FileDescriptor();
    FileDescriptor(const FileDescriptor &other);
    FileDescriptor(const char *path);
    FileDescriptor(const char *path, const FileType_t &type);
    FileDescriptor(const NamcoWorksApi::Types::String &path);
    FileDescriptor(const NamcoWorksApi::Types::String &path, const FileType_t &type);
    ~FileDescriptor();
    FileDescriptor &operator=(const FileDescriptor &other);
    bool operator==(const FileDescriptor &other) const;

    void Init(const char *path);
    void Copy(const FileDescriptor &other);
    void AutodetectType();
    bool SameAs(const FileDescriptor &other) const;
    NamcoWorksApi::Types::String GetFullPath() const;
    bool IsValid();
    bool IsFolder();
};

} } }
