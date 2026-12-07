#pragma once
#include "CriSmpTimer.h"
#include "CriSmpMvSystemTimer.h"
#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriHeap/CriAllocator.h"

class _criheap_struct;

// base CriAllocator at +0x4
class CriSmpMvSystemTimerLoc : public CriSmpMvSystemTimer, public CriAllocator
{
public:
    virtual void Start() override; // 0x004DD7D0
    virtual void Stop() override; // 0x004DD800
    virtual void Pause(int) override; // 0x004DD830
    virtual void GetTime(unsigned long long*, unsigned long long*) override; // 0x004DD890
    virtual ~CriSmpMvSystemTimerLoc(); // 0x004DD770
    virtual void Destroy(); // 0x004DD7A0
    virtual void Update() {}  // CriSmpMvSystemTimer::Update (2.68 reference order: Destroy, Update) // 0x0075B850

    _criheap_struct *m_heap;            // +0x04
    CriSmpTimer *m_pTimer;              // +0x08
    int m_paused;                         // +0x0C
    char m_unknown10[8];                      // +0x10
    unsigned __int64 m_lastTime;          // +0x18 the timer's
    unsigned __int64 m_unit;              // +0x20
    unsigned __int64 m_pausedTime;        // +0x28 the time before the pause

    // Not laid out as real members (multiple bases); flat view from offset 0:
    //   +0x000  undefined * * (4 bytes, seen in 1)
    //   +0x004  undefined4   (4 bytes, seen in 1)
    //   +0x008  int *        (4 bytes, seen in 4)
    //   +0x00C  int          (4 bytes, seen in 2)
    //   +0x018  uint         (4 bytes, seen in 2)
    //   +0x01C  int          (4 bytes, seen in 2)
    //   +0x020  undefined4   (4 bytes, seen in 1)
    //   +0x024  undefined4   (4 bytes, seen in 1)
    //   +0x028  uint         (4 bytes, seen in 2)
    //   +0x02C  uint         (4 bytes, seen in 1)
};
