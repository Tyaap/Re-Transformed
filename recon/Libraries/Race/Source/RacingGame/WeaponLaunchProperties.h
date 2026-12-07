#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"
#include "Libraries/Race/Source/RacingGame/WeaponSurfaceTypes.h"

class Racer;
namespace SlSimdMath { class SlVector4; }

class WeaponLaunchProperties
{
public:
    static SlSimdMath::SlVec ms_DefaultPosition;
    WeaponLaunchProperties &operator=(const WeaponLaunchProperties &other);  // 0x006CC640
    WeaponLaunchProperties();  // 0x006B1F40
    // operator=(const WeaponLaunchProperties&);  // 0x006CC640

    WeaponType m_type; // +0x0
    Racer * m_pRacer; // +0x4
    Racer * m_pTarget; // +0x8
    int m_targetIndex; // +0xC
    WeaponSurfaceTypes m_surface; // +0x10
    int m_launcher; // +0x14
    float m_fireDelay; // +0x18
    SlSimdMath::SlVector4 m_position; // +0x20
    SlSimdMath::SlVector4 m_direction; // +0x30
    SlSimdMath::SlVector4 m_direction2; // +0x40
    int m_alternate; // +0x50
    SlSimdMath::SlVector4 m_vectorA; // +0x60
    SlSimdMath::SlVector4 m_vectorB; // +0x70
    SlSimdMath::SlVector4 m_targetPosition; // +0x80
    unsigned int m_flags; // +0x90
    Racer * m_pOther; // +0x94
    int m_variant; // +0x98
    int m_shots; // +0x9C
    int m_launchGroup; // +0xA0
    unsigned int m_ignoreMask; // +0xA4
};
