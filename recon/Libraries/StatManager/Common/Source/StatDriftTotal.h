#pragma once
#include "Libraries/StatData/Common/Source/StatDriftTotal_Params.h"
#include "Libraries/StatManager/Common/Source/StatTimer.h"

class StatDriftTotal : public Stat_Base
{
public:
    virtual unsigned int GetHash() override; // 0x00609E70
    virtual void GetStatSize() override; // 0x004EC020
    virtual void Write(unsigned char*&, unsigned int&) override; // 0x004EC030
    virtual ~StatDriftTotal(); // 0x004EC040
    virtual int Update() override; // 0x004EBFD0

    StatDriftTotal(::Stat_BaseParams*);  // 0x004EBF60 [vtable-ref]

    StatDriftTotal_Params m_params; // +0x10
};
