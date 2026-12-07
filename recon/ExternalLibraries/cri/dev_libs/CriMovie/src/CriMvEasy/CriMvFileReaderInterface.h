#pragma once

class CriMvFileReaderInterface
{
public:
    virtual void Open(char*) = 0;
    virtual void Close() = 0;
    virtual void Read(unsigned char*, long long) = 0;
    virtual int GetOpenStatus() = 0;
    virtual int GetCloseStatus() = 0;
    virtual int GetReadStatus() = 0;
    virtual long long GetReadSize() = 0;
    virtual long long Seek(long long, int) = 0;
    virtual long long GetFileSize() = 0;
    virtual ~CriMvFileReaderInterface() {} // 0x004DD920
};
