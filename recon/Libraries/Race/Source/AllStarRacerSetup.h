#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

namespace SlSimdMath { class SlVector4; }

namespace AllStar {
class AllStarRacerSetup
{
public:
    AllStarRacerSetup() : m_topSpeedMul(1.0f) { SlSimdMath::SlVec(g_SlVector4_Zero).Store(m_modelOffset); }

    SlSimdMath::SlVector4 m_modelOffset; // +0x0
    float m_topSpeedMul; // +0x10
};
}
