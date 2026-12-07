#pragma once
#include "CarEngine.h"
#include "CarGearbox.h"
#include "CarDriveDifferential.h"

class CarDifferential;
class CarDriveLineComponents;

class CarDriveLine
{
public:
    CarDriveLine();
    virtual ~CarDriveLine();
    float CalcEffectiveInertia();
    void CalcEngineAutoClutch();
    void UpdateSetup() { m_pEngine->UpdateSetup(); m_pGearbox->UpdateSetup(static_cast<float>(m_pEngine->m_maxRotations * 9.549296f)); m_pDifferential->UpdateSetup(); }  // no PC copy
    // CarDriveLine();  // 0x004D5C40
    // ~CarDriveLine();  // 0x004D5CA0
    // ~CarDriveLine();  // 0x004D5CF0
    void CalcForces(float);  // 0x004D5D10
    void PostWheelIntegration(float, float, float);  // 0x004D5FB0
    // CalcEffectiveInertia();  // 0x004D60E0
    void LockSystemToWheels();  // 0x004D6150
    // CalcEngineAutoClutch();  // 0x004D6260

    CarDrivelineSetup * m_pSetup; // +0x4
    CarDriveLineComponents * m_pComponents; // +0x8
    CarEngine * m_pEngine; // +0xC
    CarGearbox * m_pGearbox; // +0x10
    CarDifferential * m_pFrontDifferential; // +0x14
    CarDifferential * m_pRearDifferential; // +0x18
    CarDriveDifferential * m_pDifferential; // +0x1C
    float m_clutch; // +0x20
    float m_clutchSlip; // +0x24
    float m_autoClutch; // +0x28
    float m_clutchTorque; // +0x2C
    float m_driveTorque; // +0x30
    int m_automatic; // +0x34
    int m_tractionControl; // +0x38
    int m_drivingAid; // +0x3C
    int m_wheelAids; // +0x40
    int m_tractionLimited; // +0x44
    int m_wheelFlagged; // +0x48
};
