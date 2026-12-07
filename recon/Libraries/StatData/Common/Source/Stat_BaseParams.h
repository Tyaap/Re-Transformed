#pragma once
#include "SlCore/Common/SlStringT.h"

class Stat_BaseParams
{
public:
    // Guessed: the names (the old file-local consts of StatManager.cpp), after the stat class StatManager::CreateStat makes. The type of a stat, in m_type.
    enum { kStatType_DriftTotal = 1, kStatType_Timer = 2, kStatType_Simple = 3 };
    virtual ~Stat_BaseParams() {} // 0x004EBCA0
    virtual void Write(unsigned char*&, unsigned int&) {} // 0x0079C370
    virtual unsigned int GetValueSize() = 0;
    virtual void GetValue(void*) = 0;
    virtual void SetValueFromEditor(void*) = 0;
    virtual int GetStatSize() = 0;
    virtual void SetData(void*) = 0;

    SlStringT<char> GetName() const;  // 0x004EBA00
    void WriteHeader(unsigned char*&, unsigned int&);  // 0x004EBA30
    Stat_BaseParams(int, unsigned int, SlStringT<char>, int);  // 0x004EFEF0

    int m_type; // +0x4
    unsigned int m_hash; // +0x8
    char m_name[64]; // +0xC
    unsigned int m_nameLength; // +0x4C
    int m_flags; // +0x50
};
