#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

class SlCollisionObject;
namespace SlSimdMath { class SlVector4; }

class SlCameraSubject
{
public:
    virtual ~SlCameraSubject() {} // 0x008D2140
    virtual void Update(float); // 0x0068CB30
    virtual void Reset(); // 0x004BE700
    virtual void ResetFrameVars(); // 0x004BE810

    SlCameraSubject() { m_pCollisionObject = 0; m_pOwner = 0; m_unknownD0 = 0; ClearState(); }

    void ClearState();  // 0x004BE710

    SlCollisionObject * m_pCollisionObject; // +0x10
    SlSimdMath::SlMatrix4 m_transform; // +0x20
    SlSimdMath::SlVector4 m_velocity; // +0x60
    SlSimdMath::SlVector4 m_size; // +0x70
    SlSimdMath::SlVector4 m_up; // +0x80
    float m_airTime; // +0x90
    float m_slipAngle; // +0x94
    float m_revFraction; // +0x98
    float m_boostAmount; // +0x9C
    float m_boostShake; // +0xA0
    float m_brake; // +0xA4
    float m_lagBlend; // +0xA8
    unsigned int m_sliding; // +0xAC
    float m_steer; // +0xB0
    float m_slopeAngle; // +0xB4
    unsigned int m_boostLevel; // +0xB8
    unsigned int m_drifting; // +0xBC
    unsigned int m_lookBehind; // +0xC0
    float m_twist; // +0xC4
    float m_twistTan; // +0xC8
    void * m_pOwner; // +0xCC
    unsigned int m_unknownD0; // +0xD0
    float m_sideHit; // +0xD4
    SlSimdMath::SlVector4 m_impulse; // +0xE0
    SlSimdMath::SlVector4 m_vectorF0; // +0xF0
    SlSimdMath::SlVector4 m_lookBackTarget; // +0x100
    unsigned int m_lookingBack; // +0x110
    SlSimdMath::SlVector4 m_shake; // +0x120
};
