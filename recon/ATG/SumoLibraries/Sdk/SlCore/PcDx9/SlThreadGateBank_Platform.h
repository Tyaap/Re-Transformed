#pragma once

class SlThreadGateSlow;

class SlThreadGateBank_Platform
{
public:
    SlThreadGateBank_Platform() : m_count(0), m_pGates(0) {}
    ~SlThreadGateBank_Platform() { if (m_pGates != 0) { Kill(); } }
    void Wait(int);  // 0x00605E10
    void Signal(int);  // 0x00605E90
    void SignalAll();  // 0x00605ED0
    void SignalMask(unsigned int);  // 0x00605F10
    void Kill();  // 0x00605F70
    void Init(int);  // 0x00605FF0

    int m_count; // +0x0
    SlThreadGateSlow * m_pGates; // +0x4
};

class SlThreadGateSlow
{
public:
    SlThreadGateSlow();  // 0x00418000
    ~SlThreadGateSlow();  // 0x00418060

    volatile long m_state; // +0x0
    void * m_event; // +0x4
};

// SlThreadGateSlow's m_state values
const long kGate_Shut = 0;
const long kGate_Signalled = 1;
const long kGate_Waiting = 2;
