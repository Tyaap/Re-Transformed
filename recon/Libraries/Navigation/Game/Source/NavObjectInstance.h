#pragma once
#include "NavRacingLineLocation.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

class NavRacingLineTracker;
namespace SlSimdMath { class SlVector4; }

class NavObjectInstance
{
public:
    void CalculateSides();  // forwards to m_location (inlined on the PC)
    void Clear();
    int ProjectForwards(NavRacingLineTracker*, NavRacingLineLocation*);
    static NavObjectInstance *Allocate();
    static unsigned int ms_uiAllocatedInstances;  // 0x00E9AA28
    static unsigned int ms_uiAllocatedInstancesMax;  // 0x00E9AA2C
    static NavObjectInstance ms_aPool[256];  // 0x00EC2050
    NavObjectInstance();  // 0x004E6C90
    // Clear();  // 0x004E6CF0
    // ProjectForwards(NavRacingLineTracker*, NavRacingLineLocation*);  // 0x004E6DA0
    // Allocate() static;  // 0x004E7360

    SlSimdMath::SlVector4 m_acrossRadiusPlus; // +0x0
    SlSimdMath::SlVector4 m_acrossRadiusMinus; // +0x10
    SlSimdMath::SlVector4 m_acrossCombinedPlus; // +0x20
    SlSimdMath::SlVector4 m_acrossCombinedMinus; // +0x30
    SlSimdMath::SlVector4 m_upRadiusPlus; // +0x40
    SlSimdMath::SlVector4 m_upRadiusMinus; // +0x50
    SlSimdMath::SlVector4 m_radius; // +0x60
    SlSimdMath::SlVector4 m_combinedRadius; // +0x70
    unsigned int m_edgeFlags; // +0x80
    float m_priority; // +0x84
    int m_doNotProject; // +0x88
    NavRacingLineLocation m_location; // +0x90
    NavRacingLineTracker * m_pTracker; // +0xE0
    unsigned int m_userData; // +0xE4
    NavObjectInstance * m_pNext; // +0xE8
    float m_lookRange; // +0xEC
};
