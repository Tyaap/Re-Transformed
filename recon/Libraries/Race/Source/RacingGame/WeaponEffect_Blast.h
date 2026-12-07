#pragma once
#include "WeaponEffectBlastTypes.h"
#include "Libraries/Race/Source/status_type.h"
#include "WeaponEffect_Base.h"
#include "Libraries/Race/Source/RacingGame/GenHashTable_GameEffectHashes.h"
#include "Libraries/Race/Source/GenHashTable_FruitMachineAwards.h"

class SlBody;
class WeaponSetup_Blast;
namespace SlSimdMath { class SlMatrix4; }
namespace SlSimdMath { class SlVector4; }

class WeaponEffect_Blast : public ::WeaponEffect_Base
{
public:
    virtual ~WeaponEffect_Blast() {} // 0x007F92A0
    virtual void InitialiseService() override; // 0x007F7D80
    virtual void UpdateService(float) override; // 0x008B64B0
    virtual void SetStatusEffect(::status_type) override; // 0x007F8090
    virtual int GetCollisionDir(const SlSimdMath::SlVector4&) override; // 0x007F8470
    virtual void Reset() override; // 0x007F7DD0
    virtual void EffectEnabled() override; // 0x007F7E30
    virtual void UpdateEffect(float) override; // 0x007F8260
    virtual unsigned int GetSlowdownHalved(int effectHash) override { return effectHash == FM_BLASTDEFENCE; } // 0x007F9290

    void SetBlastSource(const SlBody *body);  // 0x006C3130 (inline, WeaponObject.cpp)
    void SetBlastParameters(const BlastParameters &parameters, WeaponSetup_Blast *setup);  // 0x006C1F40 (inline, WeaponObject.cpp)

    int GetPlayFlipAnim();  // 0x007F80E0
    bool DetermineHitLevel();  // 0x007F80F0
    WeaponEffect_Blast()  // 0x007F9240
        : WeaponEffect_Base(GameEffectHash_TNT_Status_01)
    {
        m_parameters.m_radiusMin = 0.0f;
        m_parameters.m_radiusMax = 0.0f;
        m_parameters.m_allStar = 0;
        m_parameters.m_strengthMin = 0.0f;
        m_parameters.m_strengthMax = 0.0f;
        m_parameters.m_timeRemaining = 0.0f;
    }

    SlSimdMath::SlMatrix4 m_sourceMatrix; // +0xA0
    SlSimdMath::SlVector4 m_sourceVelocity; // +0xE0
    SlSimdMath::SlVector4 m_pushDirection; // +0xF0
    WeaponSetup_Blast * m_pBlastSetup; // +0x100
    int m_bPlayFlipAnim; // +0x104
    int m_bFirstUpdate; // +0x108
    BlastParameters m_parameters; // +0x10C
    SlSimdMath::SlVector4 m_blastOrigin; // +0x130
};
