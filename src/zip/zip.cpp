// zip_* from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
#include "zip/zip.h"
#include <cstdlib>
#include <cstring>

char g_zip_fopen_filename[255];
int g_zip_fopen_flags;
int g_nZipIsFOpen;

// 0x461db4
void MarkFOpen(const char *name, int flags)
{
    strcpy(g_zip_fopen_filename, name);
    g_zip_fopen_flags = flags;
    g_nZipIsFOpen = 1;
}

// 0x461df8
void MarkFClose()
{
    g_zip_fopen_filename[0] = '\0';
    g_zip_fopen_flags = 0;
    g_nZipIsFOpen = 0;
}

// 0x461e20: only opens for reading (flag bit 1)
unzFile zip_open(const char *path, int flags)
{
    if ((flags & 2) == 0)
        return nullptr;
    return unzOpen(path);
}

// 0x461e34
int zip_close(unzFile archive)
{
    MarkFClose();
    return unzClose(archive) != UNZ_OK ? -1 : 0;
}

// 0x461e60
unzFile zip_fopen(unzFile archive, const char *name, int flags)
{
    unzCloseCurrentFile(archive);
    if ((flags & 1) != 0 && unzLocateFile(archive, name, 1) == UNZ_OK && unzOpenCurrentFile(archive) == UNZ_OK) {
        MarkFOpen(name, flags);
        return archive;
    }
    return nullptr;
}

// 0x461f00: -1 on a read error
int zip_fread(unzFile archive, void *buffer, unsigned int count)
{
    int result = unzReadCurrentFile(archive, buffer, count);
    return result < 0 ? -1 : result;
}

// 0x461ed4: -1 on an error
int zip_fclose(unzFile archive)
{
    MarkFClose();
    return unzCloseCurrentFile(archive) != UNZ_OK ? -1 : 0;
}

// 0x461f20: 0 when some entry's "/"-prefixed name contains "/name/" ('\' becomes '/'), else -1.
// The game tests the first byte of the fresh malloc block (not the name) for '/', and only then leaves the leading '/' out.
int zip_is_dir(unzFile archive, const char *name)
{
    int length = (int)strlen(name);
    char *folder = (char *)malloc((size_t)(long)(length + 3));
    if (*folder == '/') {
        *folder = '\0';
    } else {
        folder[1] = '\0';
        *folder = '/';
    }
    char *end = strcpy(folder + strlen(folder), name) + length;
    if (name[length - 1] != '\\' && name[length - 1] != '/') {
        end[0] = '/';
        end[1] = '\0';
    }
    for (long i = 0; (int)i <= length; i++) {
        if (folder[i] == '\\')
            folder[i] = '/';
    }
    unzGoToFirstFile(archive);
    do {
        unz_file_info info;
        char entry[0x100];
        char slashed[0x100];
        unzGetCurrentFileInfo(archive, &info, entry, 0x100, nullptr, 0, nullptr, 0);
        slashed[0] = '/';
        size_t entryLength = strlen(entry);
        memcpy(slashed + 1, entry, entryLength); // no terminator is written, as in the game
        if (strstr(slashed, folder) != nullptr) {
            free(folder);
            return 0;
        }
    } while (unzGoToNextFile(archive) != UNZ_END_OF_LIST_OF_FILE);
    free(folder);
    return -1;
}

// 0x4620e0: 0 when found, -1 when not. A folder gets size 0 and flag bit 0x4000.
int zip_stat(unzFile archive, const char *name, int flags, unz_file_info *info)
{
    (void)flags;
    char entry[0x100];
    entry[0] = '\0';
    memset(entry + 1, 0, 0xfe);
    if (g_nZipIsFOpen != 0)
        unzCloseCurrentFile(archive);
    if (unzLocateFile(archive, name, 1) == UNZ_OK) {
        strcpy(entry, name);
        int result = unzGetCurrentFileInfo(archive, info, entry, 0xff, nullptr, 0, nullptr, 0);
        if (g_nZipIsFOpen != 0)
            zip_fopen(archive, g_zip_fopen_filename, g_zip_fopen_flags);
        return result != UNZ_OK ? -1 : 0;
    }
    if (zip_is_dir(archive, name) == 0) {
        info->uncompressed_size = 0;
        info->flag |= 0x4000;
        return 0;
    }
    return -1;
}
