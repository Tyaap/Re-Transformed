#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SlPhysics/Common/Car/SlCarSetup.h"

class CarPhysics;

class CarInAir
{
public:
    CarInAir(CarPhysics &);
    virtual ~CarInAir();
    void Reset();
    void UpdateVelocity(float dt) { ApplyDampen(dt); ApplyOrientate(dt); ApplyAfterTouch(dt); m_allowOrientate[0] = 1; m_allowOrientate[1] = 1; m_allowAfterTouch = 1; }  // no PC copy
    // CarInAir(CarPhysics&);  // 0x004C2CB0
    // ~CarInAir();  // 0x004C2D20
    void InitialiseAsInAir();  // 0x004C2D70
    void CalcForces(float);  // 0x004C2D90
    void ApplyAfterTouch(float);  // 0x004C2E70
    void ApplyOrientate(float);  // 0x004C3470
    void ApplyDampen(float);  // 0x004C4590

    CarInAirSetup * m_pSetup; // +0x10
    CarPhysics * m_pCar; // +0x14
    SlSimdMath::SlMatrix4 m_orientation; // +0x20
    int m_justLeftGround; // +0x60
    int m_allowOrientate[2]; // +0x64
    int m_allowAfterTouch; // +0x6C
    int m_orientateState; // +0x70
    float m_groundTimer; // +0x74
    float m_wheelContactTimer; // +0x78
    float m_airTime; // +0x7C
    float m_afterTouch[2]; // +0x80
};
