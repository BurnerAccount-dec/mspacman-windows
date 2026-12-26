// The small zip_* layer over minizip that libfmk.so links in. It remembers the entry zip_fopen opened so zip_stat can
// reopen it after looking another one up.
#pragma once
#include "unzip.h"

unzFile zip_open(const char *path, int flags);
int zip_close(unzFile archive);
unzFile zip_fopen(unzFile archive, const char *name, int flags);
int zip_fread(unzFile archive, void *buffer, unsigned int count);
int zip_fclose(unzFile archive);
int zip_is_dir(unzFile archive, const char *name);
int zip_stat(unzFile archive, const char *name, int flags, unz_file_info *info);
void MarkFOpen(const char *name, int flags);
void MarkFClose();

extern char g_zip_fopen_filename[255];
extern int g_zip_fopen_flags;
extern int g_nZipIsFOpen;
