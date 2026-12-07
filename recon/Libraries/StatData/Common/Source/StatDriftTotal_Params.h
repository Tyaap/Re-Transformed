#pragma once
#include "Stat_BaseParams.h"

class StatDriftTotal_Params : public ::Stat_BaseParams
{
public:
    virtual void Write(unsigned char*&, unsigned int&) override; // 0x004EFE90
    virtual unsigned int GetValueSize() override; // 0x004EBF30
    virtual void GetValue(void*) override; // 0x004EBF40
    virtual void SetValueFromEditor(void*) override; // 0x004EBF50
    virtual int GetStatSize() override; // 0x004EFEE0
    virtual void SetData(void*) override; // 0x004EBD40

    unsigned int m_driftBest; // +0x54
    unsigned int m_driftCount; // +0x58
    unsigned int m_total; // +0x5C
};
