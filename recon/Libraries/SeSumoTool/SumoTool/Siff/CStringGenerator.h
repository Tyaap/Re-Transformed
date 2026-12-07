#pragma once
#include "SlMemory/Common/SlMemory.h"

class CStringGenerator
{
public:
    virtual void GenerateString(unsigned char*) = 0;
    virtual ~CStringGenerator() {} // 0x00496780

    CStringGenerator() : m_unknown4(0), m_refCount(0) {}
    static void *operator new(unsigned int size) { return SumoToolGlobalMalloc(size, 1, 0, 0); }
    static void *operator new(unsigned int, void *memory) { return memory; }
    static void operator delete(void *memory) { SumoToolGlobalFree(memory, 0); }

    unsigned int m_unknown4; // +0x4
    int m_refCount; // +0x8
};
