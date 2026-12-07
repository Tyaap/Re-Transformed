#pragma once
#include "SlPhysics/Common/SlCoreDataCurve.h"

class SlXMLAttribute;

class BoatControlsSetup
{
public:
    BoatControlsSetup();
    ~BoatControlsSetup();  // 0x004ACD00
    // BoatControlsSetup();  // 0x004B9440
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004BB630

    float m_mFNitroSpeed; // +0x0
    float m_mFRestoreSteerSpeed; // +0x4
    float m_mFSteerSpeed; // +0x8
    float m_mFThrottleSpeed; // +0xC
    SlCoreDataCurve m_forwardPreseve; // +0x10
    float m_mFMaxSpeedPreserveMPH; // +0x38
    SlCoreDataCurve m_steerReduce; // +0x3C
    float m_controlMapPower[7]; // +0x64
    float m_mFTiltControlPower; // +0x80
    SlCoreDataCurve m_maxTurnAngle; // +0x84
    float m_mFMaxTurnAngleNoThrottleMul; // +0xAC
};
