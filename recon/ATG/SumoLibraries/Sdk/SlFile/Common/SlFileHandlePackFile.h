#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SlFileHandle.h"

struct SlPackFileTOCEntry;

class SlFileHandlePackFile : public SlFileHandle
{
public:
    virtual unsigned int GetSize() const override; // 0x008F56F0
    virtual SlFileDevice GetDevice() const override; // 0x0045FC10
    virtual const SlStringT<char> & GetPathAndFilename() const override; // 0x008F5700
    virtual bool FileThread_IsFileOpen() override; // 0x008F5710
    virtual unsigned int FileThread_Open() override; // 0x008F5720
    virtual unsigned int FileThread_Read(void*, unsigned int) override; // 0x008F5750
    virtual unsigned int FileThread_Write(const void*, unsigned int) override; // 0x005C3580
    virtual unsigned int FileThread_Seek(unsigned int) override; // 0x008F5780
    virtual unsigned int FileThread_Close() override; // 0x0045FC10
    virtual ~SlFileHandlePackFile() {} // 0x008F5830

    SlFileHandlePackFile(const SlPackFileTOCEntry*, SlFileHandle*, const SlStringT<char>&);  // 0x008F57A0

    SlFileHandle * m_pPack; // +0x40
    const SlPackFileTOCEntry * m_pEntry; // +0x44
    SlStringT<char> m_path; // +0x48
};
