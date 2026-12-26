// NamcoWorksApi::Streams::Stream and the classes built on it (libfmk.so, arm64).
// Virtual order matches the game's vtables: ~Stream, Open, Close, ReadBuffer, WriteBuffer, Seek, Pos, Size, IsOpen,
// then (FileStream) IsFolder, CreateFolder.
#pragma once
#include <cstdio>
#include "unzip.h"
#include "NamcoWorksApi/Types/String.h"

namespace NamcoWorksApi { namespace Streams {

class Stream
{
public:
    enum OpenMode {
        OPEN_READ = 0,       // "rb"
        OPEN_READWRITE = 1,  // "r+b"
        OPEN_WRITE = 2,      // "wb"
        OPEN_APPEND = 3      // "a+b"
    };
    enum SeekPos {
        SEEK_POS_CURRENT = 0,
        SEEK_POS_BEGIN = 1,
        SEEK_POS_END = 2
    };

    Stream();
    virtual ~Stream();
    virtual bool Open(OpenMode mode) = 0;
    virtual int Close();
    virtual int ReadBuffer(void *buffer, int count) = 0;
    virtual int WriteBuffer(const void *buffer, int count) = 0;
    virtual bool Seek(SeekPos from, int offset) = 0;
    virtual int Pos() = 0;
    virtual int Size() = 0;
    virtual bool IsOpen() = 0;

    signed char ReadInt8();
    unsigned char ReadUInt8();
    short ReadInt16();
    unsigned short ReadUInt16();
    int ReadInt32();
    unsigned int ReadUInt32();
    short ReadInt16BE();
    unsigned short ReadUInt16BE();
    int ReadInt32BE();
    unsigned int ReadUInt32BE();
    float ReadFloat();
    void ReadString(char *text);
    void ReadLongString(char *text);
    void ReadNullTerminatedString(char *text);
    int ReadLineCRLF(char *text, int size);
    void ReadLine(char *text, int size);

    bool WriteInt8(signed char value);
    bool WriteUInt8(unsigned char value);
    bool WriteInt16(short value);
    bool WriteUInt16(unsigned short value);
    bool WriteInt32(int value);
    bool WriteUInt32(unsigned int value);
    bool WriteFloat(float value);
    bool WriteString(const char *text);
    bool WriteLongString(const char *text);
    bool WriteStringBuffer(const char *text);
};

class FileStream : public Stream
{
public:
    char *m_szFileName;     // 0x08
    int m_nSize;            // 0x10: -1 until Size() looks it up, -2 for a folder; excludes the encryption header
    int m_nHeaderSize;      // 0x14: 6 ("alumoc") for an encrypted file, else 0

    FileStream(const char *fileName);
    ~FileStream() override;
    virtual bool IsFolder() = 0;
    virtual int CreateFolder(const char *path, const char *name) = 0;
    char *GetFileName();
};

// A file inside the .apk
class ZipFileStream : public FileStream
{
public:
    unzFile m_pFile;        // 0x18

    ZipFileStream(const char *fileName);
    ~ZipFileStream() override;
    bool Open(OpenMode mode) override;
    int Close() override;
    int ReadBuffer(void *buffer, int count) override;
    int WriteBuffer(const void *buffer, int count) override;
    bool Seek(SeekPos from, int offset) override;
    int Pos() override;
    int Size() override;
    bool IsOpen() override;
    bool IsFolder() override;
    int CreateFolder(const char *path, const char *name) override;
    void CheckCryptedFile();
};

// A file on disk, by its full path
class DiskFileStream : public FileStream
{
public:
    FILE *m_pFile;          // 0x18

    DiskFileStream(const char *fileName);
    ~DiskFileStream() override;
    bool Open(OpenMode mode) override;
    int Close() override;
    int ReadBuffer(void *buffer, int count) override;
    int WriteBuffer(const void *buffer, int count) override;
    bool Seek(SeekPos from, int offset) override;
    int Pos() override;
    int Size() override;
    bool IsOpen() override;
    bool IsFolder() override;
    int CreateFolder(const char *path, const char *name) override;
    void CheckCryptedFile();
};

class MemStream : public Stream
{
public:
    unsigned char *m_pBuffer;   // 0x08
    unsigned long long m_nSize; // 0x10
    long long m_nPos;           // 0x18
    bool m_bOpen;               // 0x20
    bool m_bReadMode;           // 0x21: opened with OPEN_READ
    bool m_bOwnership;          // 0x22: the buffer is deleted with the stream

    MemStream();
    MemStream(void *buffer, unsigned long long size);
    ~MemStream() override;
    bool Open(OpenMode mode) override;
    int Close() override;
    int ReadBuffer(void *buffer, int count) override;
    int WriteBuffer(const void *buffer, int count) override;
    bool Seek(SeekPos from, int offset) override;
    int Pos() override;
    int Size() override;
    bool IsOpen() override;
    void IncreaseSize(const int &count);
    unsigned char *GetBuffer();
    bool Ownership() const;
    void TakeOwnership();
    void ReleaseOwnership();
};

// A save file in the game's internal folder (Android: Context.getFilesDir())
class RMSStream : public Stream
{
public:
    char *m_szFileName;     // 0x08
    int m_nSize;            // 0x10: 0 until Size() looks it up; -1 when missing, -2 for a folder
    FILE *m_pFile;          // 0x18

    RMSStream(const char *fileName);
    ~RMSStream() override;
    bool Open(OpenMode mode) override;
    int Close() override;
    int ReadBuffer(void *buffer, int count) override;
    int WriteBuffer(const void *buffer, int count) override;
    bool Seek(SeekPos from, int offset) override;
    int Pos() override;
    int Size() override;
    bool IsOpen() override;
    char *GetFileName();
    Types::String GetRMSPath();
};

} }
