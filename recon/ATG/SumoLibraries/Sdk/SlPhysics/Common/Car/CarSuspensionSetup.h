#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

namespace SlSimdMath { class SlVector4; }

class CarSuspensionSetup
{
public:
    CarSuspensionSetup() { m_mFMaxLength = 0.15f; m_mFAntiRoll = 0.7f; m_mFExtraGraphicalMoveInY = 0.0f; m_mFSpringStrengthAtMax = 0.0f; m_mFSpringStrengthAtMin = 6000.0f; m_mFSpringDamping = 5000.0f; m_mFAntiPitch = 0.0f; m_groundMaterials = 0xFFFFFFFF; }

    float m_mFMaxLength; // +0x0
    float m_mFExtraGraphicalMoveInY; // +0x4
    float m_mFSpringStrengthAtMax; // +0x8
    float m_mFSpringStrengthAtMin; // +0xC
    float m_mFSpringDamping; // +0x10
    SlSimdMath::SlVector4 m_mVHardPoint; // +0x20
    float m_mFAntiRoll; // +0x30
    float m_mFAntiPitch; // +0x34
    unsigned int m_groundMaterials; // +0x38
};
