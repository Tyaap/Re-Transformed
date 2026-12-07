#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SlFileHandle.h"

class SlFileHandleMemory : public SlFileHandle
{
public:
    virtual unsigned int GetSize() const override; // 0x008F54C0
    virtual SlFileDevice GetDevice() const override; // 0x0045FC10
    virtual const SlStringT<char> & GetPathAndFilename() const override; // 0x008F54D0
    virtual bool FileThread_IsFileOpen() override; // 0x005FE060
    virtual unsigned int FileThread_Open() override; // 0x0045FC10
    virtual unsigned int FileThread_Read(void*, unsigned int) override; // 0x008F54E0
    virtual unsigned int FileThread_Write(const void*, unsigned int) override; // 0x005C3580
    virtual unsigned int FileThread_Seek(unsigned int) override; // 0x008F5520
    virtual unsigned int FileThread_Close() override; // 0x0045FC10
    virtual ~SlFileHandleMemory() {} // 0x008F55D0

    SlFileHandleMemory(const SlStringT<char>&, const void*, unsigned int);  // 0x008F5540

    SlStringT<char> m_path; // +0x40
    const char * m_pData; // +0x60
    unsigned int m_size; // +0x64
};
