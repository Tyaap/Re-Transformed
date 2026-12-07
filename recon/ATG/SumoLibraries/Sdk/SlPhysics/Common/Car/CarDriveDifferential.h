#pragma once
#include "SlPhysics/Common/Car/SlCarSetup.h"
#include "SlPhysics/Common/Camera/SlCarDriveLineComponent.h"

class CarDifferential;

// Base class given by hand (docs/Overrides.csv).
class CarDriveDifferential : public CarDriveLineComponent
{
public:
    CarDriveDifferential() { m_pDifferentials[0] = 0; m_pDifferentials[1] = 0; m_ratioScale = 1.0f; }
    virtual ~CarDriveDifferential();
    virtual void Reset();
    void CalcForces(float, float, float);
    float GetMaxEngineTorqueForTCS(float, float);
    void ApplyDifferential();
    void UpdateSetup();  // 0x004DB2D0
    // Reset();  // 0x004DB370
    // CalcForces(float, float, float);  // 0x004DB3B0
    void LockVelocityToWheels();  // 0x004DB510
    void UpdateMaxRotations(float);  // 0x004DB580
    void UpdateMinRotations(float);  // 0x004DB5E0
    // GetMaxEngineTorqueForTCS(float, float);  // 0x004DB640

    CarDrivelineSetup * m_pSetup; // +0x20
    CarDifferential * m_pDifferentials[2]; // +0x24
    float m_ratioScale; // +0x2C
};
