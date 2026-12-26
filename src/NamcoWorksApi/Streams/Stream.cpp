// NamcoWorksApi::Streams, from libfmk.so (arm64). Addresses are Ghidra's (image base 0x100000).
// The Read* helpers return whatever the local held when ReadBuffer reads nothing, as in the game.
#include "NamcoWorksApi/Streams/Stream.h"
#include "NamcoWorksApi/Streams/ApkManager.h"
#include "NamcoWorks/System/Crypter/CrypterClass.h"
#include "Platform/JavaBridge.h"
#include "zip/zip.h"
#include <cstring>
#include <new>
#include <sys/stat.h>

namespace NamcoWorksApi { namespace Streams {

using NamcoWorks::System::Crypter::CrypterClass;
using Types::String;

// ---------------------------------------------------------------- Stream

// 0x2d5ae0
Stream::Stream() {}

// 0x2d5ba0
Stream::~Stream()
{
    Stream::Close();
}

// 0x2b4cb8
int Stream::Close()
{
    return 0;
}

// 0x2d5c94
signed char Stream::ReadInt8()
{
    signed char value;
    ReadBuffer(&value, 1);
    return value;
}

// 0x2d5cc0
unsigned char Stream::ReadUInt8()
{
    unsigned char value;
    ReadBuffer(&value, 1);
    return value;
}

// 0x2d5cec
short Stream::ReadInt16()
{
    short value;
    ReadBuffer(&value, 2);
    return value;
}

// 0x2d5d18
unsigned short Stream::ReadUInt16()
{
    unsigned short value;
    ReadBuffer(&value, 2);
    return value;
}

// 0x2d5d44
int Stream::ReadInt32()
{
    int value;
    ReadBuffer(&value, 4);
    return value;
}

// 0x2d5e84
unsigned int Stream::ReadUInt32()
{
    unsigned int value;
    ReadBuffer(&value, 4);
    return value;
}

// 0x2d5eb0
short Stream::ReadInt16BE()
{
    unsigned short value;
    ReadBuffer(&value, 2);
    return (short)(unsigned short)(value << 8 | value >> 8);
}

// 0x2d5eec
unsigned short Stream::ReadUInt16BE()
{
    unsigned short value;
    ReadBuffer(&value, 2);
    return (unsigned short)(value << 8 | value >> 8);
}

// 0x2d5f28
int Stream::ReadInt32BE()
{
    unsigned char bytes[4];
    ReadBuffer(bytes, 4);
    return (int)((unsigned int)bytes[0] << 24 | (unsigned int)bytes[1] << 16 | (unsigned int)bytes[2] << 8 | bytes[3]);
}

// 0x2d5f74
unsigned int Stream::ReadUInt32BE()
{
    unsigned char bytes[4];
    ReadBuffer(bytes, 4);
    return (unsigned int)bytes[0] << 24 | (unsigned int)bytes[1] << 16 | (unsigned int)bytes[2] << 8 | bytes[3];
}

// 0x2d66a8
float Stream::ReadFloat()
{
    float value;
    ReadBuffer(&value, 4);
    return value;
}

// 0x2d5fc0: a length byte, then the characters
void Stream::ReadString(char *text)
{
    unsigned char length = ReadUInt8();
    if (length != 0)
        ReadBuffer(text, length);
    text[length] = '\0';
}

// 0x2d600c: a 32-bit length, then the characters
void Stream::ReadLongString(char *text)
{
    int length = (int)ReadUInt32();
    if (0 < length)
        ReadBuffer(text, length);
    text[length] = '\0';
}

// 0x2d605c
void Stream::ReadNullTerminatedString(char *text)
{
    long i = 0;
    char c = (char)ReadUInt8();
    while (c != '\0') {
        text[i] = c;
        i++;
        c = (char)ReadUInt8();
    }
    text[(int)i] = '\0';
}

// 0x2d60ac: stops at '\n' or '\r' (not stored), one byte before the end, or when the buffer is full;
// a '\r' is followed by skipping one more byte
int Stream::ReadLineCRLF(char *text, int size)
{
    unsigned int count = 0;
    char c = '\0';
    int total = Size();
    while (Pos() < total - 1 && (int)count < size - 1) {
        c = (char)ReadUInt8();
        if (c == '\n' || c == '\r')
            break;
        text[count] = c;
        count++;
    }
    text[(int)count] = '\0';
    if (Pos() < total - 1 && c == '\r')
        ReadUInt8();
    return (int)count;
}

// 0x2d617c: the character that ended the line is stored too, then the terminator after it
void Stream::ReadLine(char *text, int size)
{
    long i = 0;
    char c = (char)ReadUInt8();
    int count;
    while (true) {
        count = (int)i;
        if (c == '\r' || c == '\n')
            break;
        if (Size() <= Pos() || size - 1 <= count)
            break;
        text[i] = c;
        i++;
        c = (char)ReadUInt8();
    }
    text[count] = c;
    if (c == '\r' && Pos() < Size())
        ReadUInt8();
    text[count + 1] = '\0';
}

// 0x2d626c
bool Stream::WriteInt8(signed char value)
{
    return WriteBuffer(&value, 1) == 1;
}

// 0x2d62a4
bool Stream::WriteUInt8(unsigned char value)
{
    return WriteBuffer(&value, 1) == 1;
}

// 0x2d62dc
bool Stream::WriteInt16(short value)
{
    return WriteBuffer(&value, 2) == 2;
}

// 0x2d6314
bool Stream::WriteUInt16(unsigned short value)
{
    return WriteBuffer(&value, 2) == 2;
}

// 0x2d634c
bool Stream::WriteInt32(int value)
{
    return WriteBuffer(&value, 4) == 4;
}

// 0x2d6588
bool Stream::WriteUInt32(unsigned int value)
{
    return WriteBuffer(&value, 4) == 4;
}

// 0x2d66d4
bool Stream::WriteFloat(float value)
{
    return WriteBuffer(&value, 4) == 4;
}

// 0x2d65c0
bool Stream::WriteString(const char *text)
{
    if (text == nullptr) {
        WriteUInt8(0);
        return true;
    }
    size_t length = strlen(text);
    if (!WriteUInt8((unsigned char)length))
        return false;
    return WriteBuffer(text, (int)(length & 0xffffffff)) != 0;
}

// 0x2d6634
bool Stream::WriteLongString(const char *text)
{
    if (text == nullptr) {
        WriteUInt32(0);
        return true;
    }
    size_t length = strlen(text);
    if (!WriteUInt32((unsigned int)length))
        return false;
    return WriteBuffer(text, (int)(length & 0xffffffff)) != 0;
}

// 0x2d6708: the characters only, no length
bool Stream::WriteStringBuffer(const char *text)
{
    if (text == nullptr || *text == '\0')
        return true;
    return WriteBuffer(text, (int)strlen(text)) != 0;
}

// ---------------------------------------------------------------- FileStream

// 0x2d6760
FileStream::FileStream(const char *fileName)
{
    m_nSize = -1;
    if (fileName == nullptr) {
        m_szFileName = nullptr;
    } else {
        m_szFileName = new char[strlen(fileName) + 1];
        strcpy(m_szFileName, fileName);
    }
    m_nHeaderSize = 0;
}

// 0x2d67e0
FileStream::~FileStream()
{
    if (m_szFileName != nullptr) {
        delete[] m_szFileName;
        m_szFileName = nullptr;
    }
}

// 0x2d6914
char *FileStream::GetFileName()
{
    return m_szFileName;
}

// ---------------------------------------------------------------- ZipFileStream

// 0x2d694c
ZipFileStream::ZipFileStream(const char *fileName) : FileStream(fileName)
{
    m_pFile = nullptr;
}

// 0x2d68d4
ZipFileStream::~ZipFileStream()
{
    ZipFileStream::Close();
}

// 0x32e2e0: only OPEN_READ. Opening again reopens the entry and skips the encryption header.
bool ZipFileStream::Open(OpenMode mode)
{
    char *fileName = m_szFileName;
    if (mode != OPEN_READ || fileName == nullptr)
        return false;
    if (m_pFile == nullptr) {
        m_pFile = ApkManager::m_pInstance->ZipFileOpen(fileName, 1);
        if (m_pFile == nullptr)
            return false;
        Size();
        CheckCryptedFile();
        m_nSize = m_nSize - m_nHeaderSize;
    } else {
        Close();
        m_pFile = ApkManager::m_pInstance->ZipFileOpen(fileName, 1);
        Seek(SEEK_POS_CURRENT, m_nHeaderSize);
    }
    return true;
}

// 0x2b9b84
int ZipFileStream::Close()
{
    if (m_pFile != nullptr)
        zip_fclose(m_pFile);
    m_pFile = nullptr;
    return 0;
}

// 0x2cd718
int ZipFileStream::ReadBuffer(void *buffer, int count)
{
    if (count < 1 || buffer == nullptr)
        return 0;
    if (m_nHeaderSize == 0)
        return zip_fread(m_pFile, buffer, (unsigned int)count);
    unsigned char *bytes = new unsigned char[(long)(count + 1)];
    int read = zip_fread(m_pFile, bytes, (unsigned int)count);
    CrypterClass::DecryptByteArray(bytes, count);
    bytes[count] = '\0';
    memcpy(buffer, bytes, (long)count);
    delete[] bytes;
    return read;
}

// 0x2b4d04: the .apk is read-only
int ZipFileStream::WriteBuffer(const void *, int)
{
    return 0;
}

// 0x2b9524: zip entries cannot seek, so moving forward reads and drops bytes; Begin and End reopen the entry first
bool ZipFileStream::Seek(SeekPos from, int offset)
{
    if (from == SEEK_POS_BEGIN) {
        Close();
        Open(OPEN_READ);
        return Seek(SEEK_POS_CURRENT, offset + m_nHeaderSize);
    }
    if (from == SEEK_POS_CURRENT) {
        unsigned char *skipped = new unsigned char[(long)offset];
        ReadBuffer(skipped, offset);
        delete[] skipped;
        return true;
    }
    if (from != SEEK_POS_END)
        return false;
    Close();
    Open(OPEN_READ);
    return Seek(SEEK_POS_CURRENT, m_nSize - offset);
}

// 0x2b4d0c: always 0
int ZipFileStream::Pos()
{
    return 0;
}

// 0x32e3b8
int ZipFileStream::Size()
{
    if (m_nSize == -1) {
        unz_file_info info;
        if (ApkManager::m_pInstance->ZipFileStat(m_szFileName, &info) == -1) {
            m_nSize = -1;
        } else {
            m_nSize = (info.flag >> 14 & 1) == 0 ? (int)info.uncompressed_size : -2;
            if (m_pFile == nullptr) {
                m_pFile = ApkManager::m_pInstance->ZipFileOpen(m_szFileName, 1);
                CheckCryptedFile();
            }
        }
        m_nSize = m_nSize - m_nHeaderSize;
    }
    return m_nSize;
}

// 0x2b4cf4
bool ZipFileStream::IsOpen()
{
    return m_pFile != nullptr;
}

// 0x2b4d14
bool ZipFileStream::IsFolder()
{
    return Size() == -2;
}

// 0x2b4d3c
int ZipFileStream::CreateFolder(const char *, const char *)
{
    return 0;
}

// 0x32e134: a file whose first bytes decrypt to "alumoc" is encrypted; the header is then skipped
void ZipFileStream::CheckCryptedFile()
{
    String marker("alumoc");
    int length = marker.Length();
    if (length <= m_nSize) {
        unsigned char *bytes = new unsigned char[(long)(length + 1)];
        char *fileName = m_szFileName;
        Close();
        m_pFile = ApkManager::m_pInstance->ZipFileOpen(fileName, 1);
        Seek(SEEK_POS_CURRENT, 0);
        zip_fread(m_pFile, bytes, (unsigned int)length);
        bytes[length] = '\0';
        CrypterClass::DecryptByteArray(bytes, length);
        String header((char *)bytes);
        if (marker.Compare(header) == 0)
            m_nHeaderSize = length;
        Close();
        m_pFile = ApkManager::m_pInstance->ZipFileOpen(fileName, 1);
        Seek(SEEK_POS_CURRENT, m_nHeaderSize);
        delete[] bytes;
    }
}

// ---------------------------------------------------------------- DiskFileStream

// 0x2d691c
DiskFileStream::DiskFileStream(const char *fileName) : FileStream(fileName)
{
    m_pFile = nullptr;
}

// 0x2d681c
DiskFileStream::~DiskFileStream()
{
    DiskFileStream::Close();
}

// 0x327930: opening a stream that is already open in OPEN_READ only rewinds it; other modes reopen it
bool DiskFileStream::Open(OpenMode mode)
{
    if (m_szFileName == nullptr)
        return false;
    if (m_pFile != nullptr) {
        if (mode == OPEN_READ) {
            Seek(SEEK_POS_BEGIN, 0);
            return true;
        }
        Close();
    }
    const char *modes;
    switch (mode) {
    case OPEN_READ:
        modes = "rb";
        break;
    case OPEN_READWRITE:
        modes = "r+b";
        break;
    case OPEN_WRITE:
        modes = "wb";
        break;
    case OPEN_APPEND:
        modes = "a+b";
        break;
    default:
        return false;
    }
    m_pFile = fopen(m_szFileName, modes);
    if (m_pFile == nullptr)
        return false;
    Size();
    CheckCryptedFile();
    m_nSize = m_nSize - m_nHeaderSize;
    return true;
}

// 0x2b9a3c
int DiskFileStream::Close()
{
    int result = 0;
    if (m_pFile != nullptr)
        result = fclose(m_pFile);
    m_pFile = nullptr;
    return result;
}

// 0x2cd654
int DiskFileStream::ReadBuffer(void *buffer, int count)
{
    if (count < 1 || buffer == nullptr)
        return 0;
    size_t length = (size_t)(long)count;
    if (m_nHeaderSize == 0)
        return (int)fread(buffer, 1, length, m_pFile);
    unsigned char *bytes = new unsigned char[(long)(count + 1)];
    size_t read = fread(bytes, 1, length, m_pFile);
    CrypterClass::DecryptByteArray(bytes, count);
    bytes[length] = '\0';
    memcpy(buffer, bytes, length);
    delete[] bytes;
    return (int)(read & 0xffffffff);
}

// 0x2baa74
int DiskFileStream::WriteBuffer(const void *buffer, int count)
{
    if (count < 1 || buffer == nullptr)
        return 0;
    return (int)fwrite(buffer, 1, (long)count, m_pFile);
}

// 0x2b9a8c: Begin counts from after the encryption header
bool DiskFileStream::Seek(SeekPos from, int offset)
{
    int origin;
    if (from == SEEK_POS_BEGIN) {
        offset = offset + m_nHeaderSize;
        origin = SEEK_SET;
    } else if (from == SEEK_POS_CURRENT) {
        origin = SEEK_CUR;
    } else if (from == SEEK_POS_END) {
        origin = SEEK_END;
    } else {
        return false;
    }
    return fseek(m_pFile, (long)offset, origin) == 0;
}

// 0x2b9b4c
int DiskFileStream::Pos()
{
    return (int)ftell(m_pFile);
}

// 0x327bc4
int DiskFileStream::Size()
{
    if (m_nSize == -1) {
        struct stat info;
        if (stat(m_szFileName, &info) == -1) {
            m_nSize = -1;
        } else {
            m_nSize = ((unsigned int)info.st_mode >> 14 & 1) == 0 ? (int)info.st_size : -2;
            if (m_pFile == nullptr) {
                m_pFile = fopen(m_szFileName, "rb");
                CheckCryptedFile();
            }
        }
        m_nSize = m_nSize - m_nHeaderSize;
    }
    return m_nSize;
}

// 0x2b4cbc
bool DiskFileStream::IsOpen()
{
    return m_pFile != nullptr;
}

// 0x2b4ccc
bool DiskFileStream::IsFolder()
{
    return Size() == -2;
}

// 0x2c21e0
int DiskFileStream::CreateFolder(const char *path, const char *name)
{
    return JavaCallback_CreateFolder(path, name);
}

// 0x3277e4
void DiskFileStream::CheckCryptedFile()
{
    String marker("alumoc");
    int length = marker.Length();
    if (length <= m_nSize) {
        unsigned char *bytes = new unsigned char[(long)(length + 1)];
        Seek(SEEK_POS_BEGIN, 0);
        fread(bytes, 1, (long)length, m_pFile);
        bytes[length] = '\0';
        CrypterClass::DecryptByteArray(bytes, length);
        String header((char *)bytes);
        if (marker.Compare(header) == 0)
            m_nHeaderSize = length;
        Seek(SEEK_POS_BEGIN, 0);
        delete[] bytes;
    }
}

// ---------------------------------------------------------------- MemStream

// 0x2d5af4
MemStream::MemStream()
{
    m_pBuffer = nullptr;
    m_nSize = 0;
    m_nPos = 0;
    m_bOwnership = true;
    m_bOpen = false;
    m_bReadMode = false;
}

// 0x2d5b3c: a buffer passed in belongs to the caller
MemStream::MemStream(void *buffer, unsigned long long size)
{
    m_pBuffer = (unsigned char *)buffer;
    m_bOwnership = buffer == nullptr;
    if (buffer == nullptr)
        size = 0;
    m_nPos = 0;
    m_nSize = size;
    m_bOpen = false;
}

// 0x2d5bb4
MemStream::~MemStream()
{
    if (m_bOwnership && m_pBuffer != nullptr) {
        ::operator delete[](m_pBuffer);
        m_pBuffer = nullptr;
    }
}

// 0x2b4c10
bool MemStream::Open(OpenMode mode)
{
    m_nPos = 0;
    m_bReadMode = mode == OPEN_READ;
    m_bOpen = true;
    return true;
}

// 0x2b4c30
int MemStream::Close()
{
    m_bOpen = false;
    return 0;
}

// 0x2b9820: reads what is left when fewer than count bytes remain
int MemStream::ReadBuffer(void *buffer, int count)
{
    long long pos = m_nPos;
    int length = (int)m_nSize - (int)pos;
    if ((unsigned long long)(pos + count) <= m_nSize)
        length = count;
    memcpy(buffer, m_pBuffer + pos, (long)length);
    m_nPos = m_nPos + length;
    return length;
}

// 0x2d5a38: grows the buffer to fit
int MemStream::WriteBuffer(const void *buffer, int count)
{
    size_t length = (size_t)(long)count;
    if (m_nSize < length + (unsigned long long)m_nPos) {
        int more = ((int)m_nPos - (int)m_nSize) + count;
        IncreaseSize(more);
    }
    memcpy(m_pBuffer + m_nPos, buffer, length);
    m_nPos = m_nPos + (long long)length;
    return count;
}

// 0x2b4c38: the position stays below the size (End is counted from the last byte)
bool MemStream::Seek(SeekPos from, int offset)
{
    unsigned long long size = m_nSize;
    if (from == SEEK_POS_CURRENT)
        m_nPos = m_nPos + offset;
    else if (from == SEEK_POS_BEGIN)
        m_nPos = offset;
    else if (from == SEEK_POS_END)
        m_nPos = (long long)((size - 1) - (long long)offset);
    if (size <= (unsigned long long)m_nPos)
        m_nPos = (long long)(size - 1);
    return true;
}

// 0x2b4c8c
int MemStream::Pos()
{
    if (m_nSize <= (unsigned long long)m_nPos)
        m_nPos = (long long)m_nSize;
    return (int)m_nPos;
}

// 0x2b4ca8
int MemStream::Size()
{
    return (int)m_nSize;
}

// 0x2b4cb0
bool MemStream::IsOpen()
{
    return m_bOpen;
}

// 0x2d59b0: copies into a new buffer of the larger size; the stream owns it from then on
void MemStream::IncreaseSize(const int &count)
{
    unsigned long long size = (unsigned long long)(count + (int)m_nSize);
    unsigned char *buffer = (unsigned char *)::operator new[](size);
    if (m_nSize != 0) {
        memcpy(buffer, m_pBuffer, m_nSize);
        if (m_bOwnership && m_pBuffer != nullptr)
            ::operator delete[](m_pBuffer);
    }
    m_pBuffer = buffer;
    m_bOwnership = true;
    m_nSize = size;
}

// 0x2d5abc
unsigned char *MemStream::GetBuffer()
{
    return m_pBuffer;
}

// 0x2d5ac4
bool MemStream::Ownership() const
{
    return m_bOwnership;
}

// 0x2d5acc
void MemStream::TakeOwnership()
{
    m_bOwnership = true;
}

// 0x2d5ad8
void MemStream::ReleaseOwnership()
{
    m_bOwnership = false;
}

// ---------------------------------------------------------------- RMSStream

// 0x2d69b8
RMSStream::RMSStream(const char *fileName)
{
    m_nSize = 0;
    m_pFile = nullptr; // the game leaves this unset; Open() always sets it before it is read
    if (fileName == nullptr) {
        m_szFileName = nullptr;
        return;
    }
    m_szFileName = new char[strlen(fileName) + 1];
    strcpy(m_szFileName, fileName);
}

// 0x2d5c18: the file is not closed here
RMSStream::~RMSStream()
{
    if (m_szFileName != nullptr) {
        delete[] m_szFileName;
        m_szFileName = nullptr;
    }
}

// 0x333a90: the internal folder with a '/' after it
String RMSStream::GetRMSPath()
{
    return String(JavaCallback_GetInternalPath()) + String("/");
}

// 0x333b50
bool RMSStream::Open(OpenMode mode)
{
    if (m_szFileName == nullptr)
        return false;
    String path = GetRMSPath() + String(m_szFileName);
    const char *modes = nullptr;
    switch (mode) {
    case OPEN_READ:
        modes = "rb";
        break;
    case OPEN_READWRITE:
        modes = "r+b";
        break;
    case OPEN_WRITE:
        modes = "wb";
        break;
    case OPEN_APPEND:
        modes = "a+b";
        break;
    default:
        break;
    }
    if (modes != nullptr)
        m_pFile = fopen(path.c_str(), modes);
    bool opened = m_pFile != nullptr;
    if (opened)
        Size();
    return opened;
}

// 0x2b9a64
int RMSStream::Close()
{
    int result = 0;
    if (m_pFile != nullptr)
        result = fclose(m_pFile);
    m_pFile = nullptr;
    return result;
}

// 0x2baa34
int RMSStream::ReadBuffer(void *buffer, int count)
{
    if (count < 1 || buffer == nullptr)
        return 0;
    return (int)fread(buffer, 1, (long)count, m_pFile);
}

// 0x2baab4
int RMSStream::WriteBuffer(const void *buffer, int count)
{
    if (count < 1 || buffer == nullptr)
        return 0;
    return (int)fwrite(buffer, 1, (long)count, m_pFile);
}

// 0x2b9af0
bool RMSStream::Seek(SeekPos from, int offset)
{
    int origin;
    if (from == SEEK_POS_BEGIN)
        origin = SEEK_SET;
    else if (from == SEEK_POS_CURRENT)
        origin = SEEK_CUR;
    else if (from == SEEK_POS_END)
        origin = SEEK_END;
    else
        return false;
    return fseek(m_pFile, (long)offset, origin) == 0;
}

// 0x2b9b68
int RMSStream::Pos()
{
    return (int)ftell(m_pFile);
}

// 0x3344b4
int RMSStream::Size()
{
    int size = m_nSize;
    if (size == 0) {
        String path = GetRMSPath() + String(m_szFileName);
        struct stat info;
        size = stat(path.c_str(), &info);
        if (size != -1) {
            size = (int)info.st_size;
            if (((unsigned int)info.st_mode >> 14 & 1) != 0)
                size = -2;
        }
        m_nSize = size;
        size = m_nSize;
    }
    return size;
}

// 0x2b4d44
bool RMSStream::IsOpen()
{
    return m_pFile != nullptr;
}

// 0x2d6a38
char *RMSStream::GetFileName()
{
    return m_szFileName;
}

} }
