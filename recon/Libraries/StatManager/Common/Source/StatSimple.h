#pragma once
#include "Libraries/StatData/Common/Source/StatSimple_Params.h"
#include "Libraries/StatManager/Common/Source/StatTimer.h"

class StatSimple : public Stat_Base
{
public:
    virtual unsigned int GetHash() override; // 0x00609E70
    virtual void GetStatSize() override; // 0x004EC020
    virtual void Write(unsigned char*&, unsigned int&) override; // 0x004EC030
    virtual ~StatSimple(); // 0x004EC040
    virtual int Update() override; // 0x0045FC10

    StatSimple(::Stat_BaseParams*);  // 0x004EC080 [vtable-ref]

    StatSimple_Params m_params; // +0x10
};
