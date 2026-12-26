// NamcoWorksApi::Streams::ApkManager
// Reads the game's files straight out of the .apk (a zip) with minizip; the Android build got the path from Java (ApplicationInfo.sourceDir).
#pragma once
#include "NamcoWorksApi/Types/String.h"
#include "NamcoWorksApi/Types/HashMap.h"
#include "unzip.h"

namespace NamcoWorksApi { namespace Streams {

class ApkManager
{
public:
    unzFile m_pArchive;                                     // 0x00
    char *m_szApkPath;                                      // 0x08 (new char[0x80])
    Types::HashMap<Types::String, int> m_FileIndices;       // 0x10: entry number in the zip; -2 for a folder
    Types::HashMap<Types::String, unz_file_info> m_FileInfos; // 0x20

    static ApkManager *m_pInstance;

    ApkManager(const char *apkPath);
    ~ApkManager();

    void OpenAPK();
    void CloseAPK();
    unzFile GetAPKArchive();
    char *GetApkPath();
    int ZipFileStat(const char *path, unz_file_info *info);
    unzFile ZipFileOpen(const char *path, int mode);
};

} }

void initApkManager(const char *apkPath);
