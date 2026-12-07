#pragma once
#include "WeaponTargetLocatorTypes.h"

namespace SlSimdMath { class SlMatrix4; }
namespace SlSimdMath { class SlVector4; }

class WeaponTargetLocator
{
public:
    virtual ~WeaponTargetLocator(); // 0x00814AD0

    void DestroyBody();  // 0x008147B0
    bool IsPointInFOV(const SlSimdMath::SlVector4&);  // 0x008147C0
    void Reset();  // 0x00814B10 [callgraph2]
    bool IsCarInFront(Racer*);  // 0x00814BC0 [file-fp]
    void CalculateFOVPlanes();  // 0x00814C50
    void GetWeaponTransform(SlSimdMath::SlMatrix4&);  // 0x00814E40 [file-fp]
    WeaponTargetLocator();  // 0x00814EC0
    WeaponTarget * UpdatePotentialTargets();  // 0x00814F70 [callers2]
    void UpdateTargetLocator(float);  // 0x008151C0

    const WeaponAutoAimSetup * m_pSetup; // +0x10
    int m_planesBuilt; // +0x14
    SlSimdMath::SlVector4 m_planes[4]; // +0x20
    Racer * m_pRacer; // +0x60
    float m_unknown64; // +0x64
    SlSimdMath::SlVector4 m_muzzleOffset; // +0x70
    int m_fireHeld; // +0x80
    float m_rangeScale; // +0x84
    float m_range; // +0x88
    WeaponTarget m_targets[10]; // +0x90
    WeaponTarget * m_pTargetSlots[10]; // +0x270
    WeaponTarget * m_pBestTarget; // +0x298
    float m_unknown29C; // +0x29C
    unsigned int m_unknown2A0; // +0x2A0
    float m_unknown2A4; // +0x2A4
    unsigned int m_unknown2A8; // +0x2A8
    float m_unknown2AC; // +0x2AC
    unsigned int m_unknown2B0; // +0x2B0
    float m_unknown2B4; // +0x2B4
    int m_unknown2B8; // +0x2B8
    int m_locking; // +0x2BC
    int m_numCandidates; // +0x2C0
    int m_targetsStale; // +0x2C4
};
