#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"

class BoatInAirSetup;
class BoatPhysics;
namespace SlSimdMath { class SlVector4; }

class BoatInAir
{
public:
    // Guessed: the names (behaviour). The boat against the water, in m_state / m_previousState.
    enum
    {
        kState_Submerged = 0,
        kState_OnWater = 1,
        kState_Airborne = 2,
        kState_Collision = 3
    };

    void Reset();
    void SetState(int);
    void UpdateTimers(float);
    void ApplyDragAndDownforce();
    void ApplyForwardForcePreserve();
    void UpdateVelocity(float);
    void CalculateOrientMatrices();
    void UpdateAftertouchPitch(float, const SlSimdMath::SlMatrix4 &, SlSimdMath::SlVector4 &);
    void UpdateAftertouchYaw(float, const SlSimdMath::SlMatrix4 &, SlSimdMath::SlVector4 &);
    void UpdateAftertouchRoll(float, const SlSimdMath::SlMatrix4 &, SlSimdMath::SlVector4 &);
    explicit BoatInAir(BoatPhysics *boat) : m_pBoat(boat) { Reset(); }
    // Reset();  // 0x004D14B0
    // SetState(int);  // 0x004D1510
    // UpdateTimers(float);  // 0x004D1570
    // ApplyDragAndDownforce();  // 0x004D16B0
    // ApplyForwardForcePreserve();  // 0x004D19C0
    // UpdateVelocity(float);  // 0x004D1C10
    // CalculateOrientMatrices();  // 0x004D1D90
    // UpdateAftertouchPitch(float, const SlSimdMath::SlMatrix4&, SlSimdMath::SlVector4&);  // 0x004D1F60
    // UpdateAftertouchYaw(float, const SlSimdMath::SlMatrix4&, SlSimdMath::SlVector4&);  // 0x004D2200
    // UpdateAftertouchRoll(float, const SlSimdMath::SlMatrix4&, SlSimdMath::SlVector4&);  // 0x004D2430

    BoatPhysics * m_pBoat; // +0x0
    const BoatInAirSetup * m_pSetup; // +0x4
    SlSimdMath::SlMatrix4 m_orient; // +0x10
    int m_state; // +0x50
    int m_previousState; // +0x54
    float m_airborneTime; // +0x58
    float m_collisionTime; // +0x5C
    float m_onWaterTime; // +0x60
    float m_submergedTime; // +0x64
    float m_lastAirborneTime; // +0x68
    float m_lastOnWaterTime; // +0x6C
    float m_lastSubmergedTime; // +0x70
    float m_lastCollisionTime; // +0x74
    float m_collisionTimer; // +0x78
};
