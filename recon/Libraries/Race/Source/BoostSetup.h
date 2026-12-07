#pragma once
#include "Libraries/Race/Source/BoostLevelSetup.h"
#include "Libraries/Race/Source/BoostTypeSetup.h"

#include "Libraries/Race/Source/BoostType.h"

class SlXMLAttribute;

class BoostSystemSetup
{
public:
    ~BoostSystemSetup();  // 0x00802DD0
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x00802E20
    int GetDefaultLevel(BoostType) const;  // 0x008031A0
    float GetTimeOverride(BoostType) const;  // 0x00803240
    int GetUseCameraEffects(BoostType) const;  // 0x008032E0
    void ValidateSetup();  // 0x00803350
    BoostSystemSetup();  // 0x008033E0

    BoostLevelSetup m_levels[7]; // +0x0
    unsigned int m_overrideLevel; // +0x118
    unsigned int m_debugRenderDriftAbuse; // +0x11C
    unsigned int m_debugRender; // +0x120
    unsigned int m_numLevels; // +0x124
    unsigned int m_boostWhileBoosting; // +0x128
    float m_hudEffectMul; // +0x12C
    float m_slipStreamEffectMul; // +0x130
    float m_scale; // +0x134
    float m_rate; // +0x138
    float m_boatScale; // +0x13C
    float m_planeScale; // +0x140
    float m_carScale; // +0x144
    char m_unknown148[0x4];
    float m_assistCutOff; // +0x14C
    BoostTypeDataDefault m_pickUp; // +0x150
    BoostTypeDataPad m_pad; // +0x168
    BoostTypeDataDefault m_airRing; // +0x17C
    BoostTypeDataDefault m_boatGate; // +0x194
    BoostTypeDataDefault m_transform; // +0x1AC
    BoostTypeDataDrift m_drift; // +0x1C4
    BoostTypeDataStartLine m_startLine; // +0x1F8
    BoostTypeDataStunts m_stunts; // +0x248
    BoostTypeDataDefault m_tntBlast; // +0x264
    BoostTypeDataDefault m_nightsRing; // +0x27C
};
