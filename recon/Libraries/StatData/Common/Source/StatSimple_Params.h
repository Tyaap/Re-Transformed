#pragma once
#include "SlCore/Common/SlStringT.h"
#include "Stat_BaseParams.h"

class StatSimple_Params : public ::Stat_BaseParams
{
public:
    virtual void Write(unsigned char*&, unsigned int&) override; // 0x004EB9B0
    virtual unsigned int GetValueSize() override; // 0x004EBF30
    virtual void GetValue(void*) override; // 0x004EBFE0
    virtual void SetValueFromEditor(void*) override; // 0x004EBFF0
    virtual int GetStatSize() override; // 0x004EB9F0
    virtual void SetData(void*) override; // 0x004EC000

    StatSimple_Params(SlStringT<char>, unsigned int);  // 0x004EFFD0

    unsigned int m_value; // +0x54
};
