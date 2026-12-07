#pragma once
#include "SlMaths/Common/SlCullSphere.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlAABBCE.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"

namespace SlSimdMath { class SlVector4; }

// The light kinds: the type name is the original's (Wii U SlLightBase<SlLight>::SetType(SlLightType)); 1-4 named
// after the functions that make them (SlLight_CreateAmbient .. SlLight_CreateSpot), 0 (the constructor's) Guessed.
enum SlLightType
{
    SlLightType_None = 0,
    SlLightType_Ambient = 1,
    SlLightType_Directional = 2,
    SlLightType_Point = 3,
    SlLightType_Spot = 4
};

// Base class given by hand (docs/Overrides.csv).
class SlLight : public SlResourceHeader
{
public:
    SlLight();  // 0x005494C0

    unsigned int m_type; // +0xC SlLightType
    SlSimdMath::SlVector4 m_colour; // +0x10
    SlAABB_CE m_box; // +0x20
    SlCullSphere m_boundingSphere; // +0x40
    SlSimdMath::SlVector4 m_params; // +0x50
    SlSimdMath::SlVector4 m_params2; // +0x60
    float m_coneAngle; // +0x70
    float m_spotAngle; // +0x74
};
