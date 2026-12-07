#pragma once
#include "SlPhysics/Common/Car/SlCarSetup.h"
#include "SlPhysics/Common/Camera/SlCarDriveLineComponent.h"

// Base class given by hand (docs/Overrides.csv).
class CarGearbox : public CarDriveLineComponent
{
public:
    virtual void Reset();
    virtual void Integrate(float);
    CarGearbox() { m_pSetup = 0; m_gear = 0; }
    virtual ~CarGearbox();
    // Reset();  // 0x004B5D10
    void UpdateSetup(float);  // 0x004B5DB0
    float GetMaxSpeed() const;  // 0x004B5E40
    // Integrate(float);  // 0x004B5E70
    void CalcAutomaticGears(float, float, float);  // 0x004B5FA0
    void ChangeGearAutoClutch(int);  // 0x004B61A0
    void ChangeGearToAutoClutch(int, float);  // 0x004B61F0
    void SetGear(int);  // 0x004B6260
    unsigned int GetBestGear(float) const;  // 0x004B62C0

    CarDrivelineSetup * m_pSetup; // +0x20
    float m_shiftDownRotations[8]; // +0x24
    float m_topRotations[8]; // +0x44
    float m_finalRatios[8]; // +0x64
    float m_clutchTime; // +0x84
    int m_reverseRequested; // +0x88
    float m_clutchAmount; // +0x8C
    float m_clutchTimer; // +0x90
    int m_pendingGear; // +0x94
    int m_gear; // +0x98
};
