#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "eNavObjectType.h"

namespace SlSimdMath { class SlVector4; }

class NavObjectInfo
{
public:
    NavObjectInfo() {}
    NavObjectInfo(const NavObjectInfo&);  // 0x004E38E0
    void Setup(::eNavObjectType, float, float, float, unsigned int, float);  // 0x004E3940 [callgraph3]

    // m_flags: 0xF0 the priority class, 0xF the level in it (IsLowerPriority). kFlag_Inactive is set while the
    // tracker's object is switched off (NavObject skips such trackers); activation clears it only for the levels
    // in kFlags_Active. kKind_Mask: how NavObject projects the object (static, moving, on the same line, ignored).
    // Guessed: the names.
    enum
    {
        kFlag_Inactive = 0x2,
        kFlags_Active = 0x5,
        kKind_Static = 0x100,
        kKind_Moving = 0x200,
        kKind_SameLine = 0x400,
        kKind_Ignored = 0x800,
        kKind_Mask = 0xF00
    };

    int m_type; // +0x0
    float m_radius; // +0x4
    float m_distanceBehind; // +0x8
    float m_distanceAhead; // +0xC
    float m_priority; // +0x10
    unsigned int m_cluster14; // +0x14
    unsigned int m_cluster18; // +0x18
    unsigned int m_cluster1C; // +0x1C
    unsigned int m_flags; // +0x20
    float m_lookRange; // +0x24
    SlSimdMath::SlVector4 m_velocity; // +0x30
    unsigned int m_objectMask; // +0x40
};
