#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlPhysics/Common/SlCoreDataCurve.h"

class SlXMLAttribute;
namespace SlSimdMath { class SlVector4; }

class BoatBuoyancySetup
{
public:
    BoatBuoyancySetup();
    ~BoatBuoyancySetup();  // 0x004ACDC0
    // BoatBuoyancySetup();  // 0x004B9780
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004BB970

    float m_mFAntiRoll; // +0x0
    float m_mFAntiPitch; // +0x4
    SlSimdMath::SlVector4 m_mVBuoyancyShapeMin; // +0x10
    SlSimdMath::SlVector4 m_mVBuoyancyShapeMax; // +0x20
    float m_mFDragPower; // +0x30
    float m_mFLongitudinalDrag; // +0x34
    unsigned int m_mBNeverApplyBelowCOM; // +0x38
    float m_mFBuoyancyDragInCorner; // +0x3C
    float m_mFMaxDragSpeedIntoWaterCorner; // +0x40
    float m_mFBuoyancyDragOutCOM; // +0x44
    float m_mFMaxDragSpeedOutOfWaterCOM; // +0x48
    float m_mFRotationalDragMaxSpeed; // +0x4C
    float m_mFRotationalDragConstant; // +0x50
    float m_mFRotationalAngleMaxDrag; // +0x54
    SlCoreDataCurve m_mCBuoyancyMul; // +0x58
    SlCoreDataCurve m_mCLateralDragCoeff; // +0x80
    float m_mFLateralDragMaxSideSpeed; // +0xA8
    float m_mFLateralDragMaxSideSpeedCOM; // +0xAC
    float m_mFSlowSpeedBuoyancyMul; // +0xB0
    float m_mFSpeedForSlowBuoyancyMph; // +0xB4
    float m_mFTimeInAirForZeroDrag; // +0xB8
    float m_mFMaxDepthBeforeDragReset; // +0xBC
    float m_mFTimeAfterLandingForZeroDrag; // +0xC0
};
