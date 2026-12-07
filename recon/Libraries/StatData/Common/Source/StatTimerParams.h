#pragma once
#include "Libraries/StatData/Common/Source/Stat_BaseParams.h"

class StatTimer_Params : public ::Stat_BaseParams
{
public:
    virtual ~StatTimer_Params() {} // 0x004EBCA0
    virtual void Write(unsigned char*&, unsigned int&) override; // 0x004EFE90
    virtual unsigned int GetValueSize() override; // 0x004EBF30
    virtual void GetValue(void*) override; // 0x004EBD20
    virtual void SetValueFromEditor(void*) override; // 0x004EBD30
    virtual int GetStatSize() override; // 0x004EFEE0
    virtual void SetData(void*) override; // 0x004EBD40

    unsigned int m_timerState; // +0x54
    int m_mode; // +0x58
    float m_time; // +0x5C
};
