#pragma once
#include "Libraries/StatData/Common/Source/StatTimerParams.h"
class Stat_BaseParams;

class Stat_Base
{
public:
    virtual unsigned int GetHash() = 0;
    virtual void GetStatSize() = 0;
    virtual void Write(unsigned char*&, unsigned int&) = 0;
    virtual ~Stat_Base(); // 0x004EBCE0
    virtual int Update() = 0;

    Stat_Base() { m_enabled = 1; m_flag = 0; }  // in line in every derived constructor (no PC copy)

    int m_enabled; // +0x4
    int m_flag; // +0x8
    ::Stat_BaseParams * m_pParams; // +0xC
};

class StatTimer : public Stat_Base
{
public:
    virtual unsigned int GetHash() override; // 0x00609E70
    virtual void GetStatSize() override; // 0x004EC020
    virtual void Write(unsigned char*&, unsigned int&) override; // 0x004EC030
    virtual ~StatTimer(); // 0x004EC040
    virtual int Update() override; // 0x004EBDE0

    StatTimer(::Stat_BaseParams*);  // 0x004EBD60 [vtable-ref]
    void Start();  // 0x004EBE30 [file-fp]
    void Stop();  // 0x004EBE70

    StatTimer_Params m_params; // +0x10
    float m_lastTime; // +0x70
    int m_running; // +0x74
};
