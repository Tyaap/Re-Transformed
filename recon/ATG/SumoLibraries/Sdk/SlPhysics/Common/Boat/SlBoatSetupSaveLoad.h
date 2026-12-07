#pragma once

class SlXMLAttribute;

class BoatNitroSetup
{
public:
    BoatNitroSetup();
    void SerialiseSetup(SlXMLAttribute*, unsigned int);  // 0x004BAE00

    unsigned int m_mBAllowNitro; // +0x0
    float m_mFDragMul; // +0x4
    float m_mFPropForceMul; // +0x8
    float m_mFFallOffTime; // +0xC
    float m_mFAntiPitch; // +0x10
};

class BoatViscositySetup
{
public:
    BoatViscositySetup();
    void SerialiseSetup(SlXMLAttribute*, const char*, unsigned int);  // 0x004BC5B0

    float m_mFSlowSpeedMulUse; // +0x0
    float m_mFBuoyancyMul; // +0x4
    float m_mFWaterIntoDragMul; // +0x8
    float m_mFWaterIntoMaxDragSpeedMul; // +0xC
};
