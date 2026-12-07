#pragma once
#include "SlPhysics/Common/Camera/SlCarDriveLineComponent.h"

class CarDrivelineSetup;
class CarWheel;

// Base class given by hand (docs/Overrides.csv).
class CarDifferential : public CarDriveLineComponent
{
public:
    explicit CarDifferential(int index) { m_pWheelA = 0; m_pWheelB = 0; m_index = index; }
    virtual ~CarDifferential();
    virtual void Reset();
    void ApplyDifferential();
    void UpdateMaxRotations(float);
    void UpdateMinRotations(float);
    // Reset();  // 0x004DB0F0
    // ApplyDifferential();  // 0x004DB120
    void LockVelocityToWheels();  // 0x004DB220
    // ~CarDifferential();  // 0x004DB280

    CarDrivelineSetup * m_pSetup; // +0x20
    CarWheel * m_pWheelA; // +0x24
    CarWheel * m_pWheelB; // +0x28
    unsigned int m_unlockedSteps; // +0x2C
    float m_torque; // +0x30
    int m_index; // +0x34
};
