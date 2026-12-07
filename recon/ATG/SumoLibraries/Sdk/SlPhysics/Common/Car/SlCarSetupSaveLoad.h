#pragma once

class SlXMLAttribute;

class CarAerodynamicsDownforceSetup
{
public:
    CarAerodynamicsDownforceSetup() { m_mBApplyForce = 0; m_mFForceYPos = 0.0f; m_mFForceZPos = 0.0f; m_mFSpeedForWeightMulMph = 100.0f; m_mFWeightMulAtSpeed = 2.0f; m_mFAerodynamicCoeff = 2.0f; }
    void SerialiseSetup(SlXMLAttribute*, unsigned int, const char*);  // 0x004BD9C0

    unsigned int m_mBApplyForce; // +0x0
    float m_mFForceYPos; // +0x4
    float m_mFForceZPos; // +0x8
    float m_mFSpeedForWeightMulMph; // +0xC
    float m_mFWeightMulAtSpeed; // +0x10
    float m_mFAerodynamicCoeff; // +0x14
};

class CarNitroConfig
{
public:
    CarNitroConfig() { m_mFTorqueMul = 1.5f; m_mFExtraDragMul = 0.1f; m_mFFallOffTime = 2.0f; m_mFLongitudinalGripMultiple = 2.0f; m_mFAntiPitch = 0.9f; }
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004BDF60

    unsigned int m_mBAllowNitro; // +0x0
    float m_mFTorqueMul; // +0x4
    float m_mFExtraDragMul; // +0x8
    float m_mFFallOffTime; // +0xC
    float m_mFLongitudinalGripMultiple; // +0x10
    float m_mFAntiPitch; // +0x14
};

class CarWeightTransferSetup
{
public:
    // m_mUWeightTransferType ("m_uWeightTransferType"). Guessed: the names (the Update functions).
    enum
    {
        kWeightTransfer_Rest = 0,
        kWeightTransfer_Suspension = 1,
        kWeightTransfer_Calculated = 2
    };

    CarWeightTransferSetup() { m_mFCalcWeightTranferY = 0.05f; m_mFCalcWeightTranferZ = 0.0f; m_mFMaxLongAccel = 20.0f; m_mFMaxLatAccel = 30.0f; m_mFSuspensionWeightTypeSmooth = 0.1f; m_mBWeightRearStabilise = 1; m_mUWeightTransferType = kWeightTransfer_Calculated; }
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004BD6A0

    float m_mFCalcWeightTranferY; // +0x0
    float m_mFCalcWeightTranferZ; // +0x4
    float m_mFMaxLongAccel; // +0x8
    float m_mFMaxLatAccel; // +0xC
    float m_mFSuspensionWeightTypeSmooth; // +0x10
    unsigned int m_mBWeightRearStabilise; // +0x14
    unsigned int m_mUWeightTransferType; // +0x18
};

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlPhysics/Common/Car/CarSuspensionSetup.h"

class CarWheelSetup
{
public:
    CarWheelSetup &operator=(const CarWheelSetup &other);
    CarWheelSetup();  // 0x004B9F30
    void SerialiseSetup(SlXMLAttribute*, unsigned int, unsigned int);  // 0x004BCAC0

    float m_mFMaxSteerAngle; // +0x0
    float m_mFFwdFrictionMul; // +0x4
    float m_mFFwdFrictionMulBrake; // +0x8
    float m_mFSideFrictionMul; // +0xC
    float m_mFSideFrictionMulReverse; // +0x10
    float m_mFWheelRadiusLogic; // +0x14
    float m_mFWheelRadiusGraphical; // +0x18
    float m_mFWheelInertia; // +0x1C
    float m_mFWheelWidth; // +0x20
    float m_mFBrakeTorque; // +0x24
    float m_mFHandbrakeTorque; // +0x28
    float m_mFRollingResistanceForce; // +0x2C
    float m_mFCamber; // +0x30
    float m_mFToe; // +0x34
    float m_skidAngleStart; // +0x38
    float m_skidAngleFull; // +0x3C
    float m_surfacePhaseRate; // +0x40
    CarSuspensionSetup m_suspension; // +0x50
};

class CarAerodynamicsSetup
{
public:
    CarAerodynamicsSetup() { m_mFTerminalVelocityMph = 150.0f; m_mFExtraAccelerationRate = 0.0f; m_mFOverSpeedDrag = 15.0f; m_mFOverSpeedDragPower = 2.0f; }
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004BDAD0

    float m_mFTerminalVelocityMph; // +0x0
    float m_mFExtraAccelerationRate; // +0x4
    float m_mFOverSpeedDrag; // +0x8
    float m_mFOverSpeedDragPower; // +0xC
    CarAerodynamicsDownforceSetup m_frontDownforce; // +0x10
    CarAerodynamicsDownforceSetup m_rearDownforce; // +0x28
};
