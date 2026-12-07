#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SlFileSystemEntry.h"
#include "SlFileHandle_Platform.h"
#include "SlFileHandle.h"

class SlFileHandleDefault : public SlFileHandle
{
public:
    virtual unsigned int GetSize() const override; // 0x0060C6D0
    virtual SlFileDevice GetDevice() const override; // 0x0060C6E0
    virtual const SlStringT<char> & GetPathAndFilename() const override; // 0x0060C6F0
    virtual bool FileThread_IsFileOpen() override; // 0x0060C700
    virtual unsigned int FileThread_Open() override; // 0x0060C710
    virtual unsigned int FileThread_Read(void*, unsigned int) override; // 0x0060C730
    virtual unsigned int FileThread_Write(const void*, unsigned int) override; // 0x0060C770
    virtual unsigned int FileThread_Seek(unsigned int) override; // 0x0060C7B0
    virtual unsigned int FileThread_Close() override; // 0x0060C800
    virtual ~SlFileHandleDefault() {} // 0x0060C960

    SlFileHandleDefault(const SlStringT<char>&, SlFileSystemEntry*);  // 0x0060C840

    SlFileSystemEntry m_entry; // +0x40
    SlFileHandle_Platform m_file; // +0x8C
};
