#pragma once
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/CStringGenerator.h"

class CSizedStringGen : public CStringGenerator
{
public:
    virtual void GenerateString(unsigned char*) override; // 0x004968A0
    virtual ~CSizedStringGen(); // 0x004968C0

    CSizedStringGen() {}
    CSizedStringGen(unsigned int size) : m_uSize(size), m_pBuffer(new char[size]) { m_pBuffer[0] = 0; }

    // CSizedStringGen(unsigned int);  // 0x004967D0

    unsigned int m_uSize; // +0xC
    char * m_pBuffer; // +0x10
};
