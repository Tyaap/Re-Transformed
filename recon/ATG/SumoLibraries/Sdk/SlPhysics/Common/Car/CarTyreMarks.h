#pragma once
#include "CarTyreMarkStrip.h"

namespace SlSimdMath { class SlVector4; }

class CarTyreMarks
{
public:
    virtual ~CarTyreMarks();
    void DecayWheel(int wheel, float dt, float free);  // in line on the PC
    CarTyreMarks();  // 0x004C1440
    // ~CarTyreMarks();  // 0x004C1460
    void Create(unsigned int);  // 0x004C14D0
    void Reset();  // 0x004C1540
    void PreUpdate(float);  // 0x004C15A0
    void BreakStrip();  // 0x004C16E0
    void UpdateWheel(int, float, unsigned int, float, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);  // 0x004C1700

    Strip * m_pStrips; // +0x4
    unsigned int m_count; // +0x8
};
