// NamcoWorksApi::Streams::ApkManager, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "NamcoWorksApi/Streams/ApkManager.h"
#include "NamcoWorks/System/IO/Paths.h"
#include "zip/zip.h"
#include <cstring>

namespace NamcoWorksApi { namespace Streams {

using Types::String;

ApkManager *ApkManager::m_pInstance = nullptr;

// 0x321f48
ApkManager::ApkManager(const char *apkPath)
{
    m_pArchive = nullptr;
    m_pInstance = this;
    m_szApkPath = new char[0x80];
    strcpy(m_szApkPath, apkPath);
}

// 0x32200c
ApkManager::~ApkManager()
{
    CloseAPK();
    delete[] m_szApkPath;
    m_szApkPath = nullptr;
    m_FileInfos.clear();
    m_FileIndices.clear();
}

// 0x330478: opens the archive and indexes every entry
// by name. For each entry it also looks up the entry's folder; when the folder is already indexed it inserts it again with
// index -2, flag 0x4000 and size 0, which the map always rejects as a duplicate. Kept as in the game.
void ApkManager::OpenAPK()
{
    m_pArchive = zip_open(m_szApkPath, 2);
    if (m_pArchive == nullptr)
        return;
    int index = 0;
    unzGoToFirstFile(m_pArchive);
    while (true) {
        unz_file_info info;
        char name[0x100];
        unzGetCurrentFileInfo(m_pArchive, &info, name, 0x100, nullptr, 0, nullptr, 0);
        String fileName(name);
        String location = NamcoWorks::System::IO::Paths::GetLocation(name);
        m_FileIndices.insert(fileName, index);
        m_FileInfos.insert(fileName, info);
        Types::HashMap<String, unz_file_info>::RBTree *folder = m_FileInfos.find(location);
        if (folder != nullptr) {
            unz_file_info folderInfo;
            memcpy(&folderInfo, &folder->value, sizeof(unz_file_info));
            folderInfo.uncompressed_size = 0;
            int folderIndex = -2;
            folderInfo.flag |= 0x4000;
            m_FileIndices.insert(location, folderIndex);
            m_FileInfos.insert(location, folderInfo);
        }
        if (unzGoToNextFile(m_pArchive) == UNZ_END_OF_LIST_OF_FILE)
            break;
        index++;
    }
}

// 0x2d697c
void ApkManager::CloseAPK()
{
    if (m_pArchive != nullptr) {
        zip_close(m_pArchive);
        m_pArchive = nullptr;
    }
}

unzFile ApkManager::GetAPKArchive()
{
    return m_pArchive;
}

char *ApkManager::GetApkPath()
{
    return m_szApkPath;
}

// 0x32df28: -1 when the path is not in the archive
int ApkManager::ZipFileStat(const char *path, unz_file_info *info)
{
    Types::HashMap<String, unz_file_info>::RBTree *node = m_FileInfos.find(String(path));
    if (node == nullptr)
        return -1;
    unz_file_info copy;
    memcpy(&copy, &node->value, sizeof(unz_file_info));
    memcpy(info, &copy, sizeof(unz_file_info));
    return 0;
}

// 0x32dfe8: closes the entry that was open, then (mode bit 1) walks from the first entry to the indexed one and opens it.
// Returns the archive handle with that entry open, or null.
unzFile ApkManager::ZipFileOpen(const char *path, int mode)
{
    unzCloseCurrentFile(m_pArchive);
    if ((mode & 1) != 0) {
        Types::HashMap<String, int>::RBTree *node = m_FileIndices.find(String(path));
        if (node != nullptr) {
            int remaining = node->value;
            int result = unzGoToFirstFile(m_pArchive);
            while (result == UNZ_OK) {
                if (remaining == 0) {
                    if (unzOpenCurrentFile(m_pArchive) == UNZ_OK)
                        return m_pArchive;
                    break;
                }
                remaining--;
                result = unzGoToNextFile(m_pArchive);
            }
        }
    }
    return nullptr;
}

} }

// 0x321fc4
void initApkManager(const char *apkPath)
{
    new NamcoWorksApi::Streams::ApkManager(apkPath);
}
