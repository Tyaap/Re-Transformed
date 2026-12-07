#pragma once
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/RacingGame/GenHashTable_GameEffectHashes.h"
#include "Libraries/Race/Source/RacingGame/WeaponEffect_Base.h"

class GameEffectAnimation;
class SeInstanceTransformNode;
class WeaponEffectSetup;
namespace SlSimdMath { class SlVector4; }

class WeaponEffect_IceCannon : public ::WeaponEffect_Base
{
public:
    // m_frozen: the freeze strength; IncrementStrength counts it up and past kMaxStrength back to kStrength_None.
    // Guessed: kStrength_None, kStrength_First
    enum
    {
        kStrength_None = 0,
        kStrength_First = 1,
        kStrength_Second = 2,
        kStrength_Third = 3,
        kMaxStrength = kStrength_Third
    };

    virtual ~WeaponEffect_IceCannon(); // 0x007F4E90
    virtual void InitialiseService() override; // 0x007F5660
    virtual void UpdateService(float) override; // 0x007F4ED0
    virtual void UpdateServicePostIntegrate(float) override; // 0x007F5330
    virtual void SetSlowdownSeverity(SlowdownSeverity, SlowdownOriginator) override; // 0x007F4E60
    virtual void CancelEffects() override; // 0x007F5130
    virtual int ReadyToDisable() override; // 0x007F5020
    virtual int GetCollisionDir(const SlSimdMath::SlVector4&) override; // 0x00586D10
    virtual void EffectEnabled() override; // 0x007F4F30
    virtual void StartStatusParticleEffect(GenHashTable_GameEffectHashes) override; // 0x007F4FD0
    virtual void InitialiseSetupParams(WeaponEffectSetup*) override; // 0x007F4FB0
    virtual unsigned int GetSlowdownHalved(int) override; // 0x007F4E80
    virtual void ApplyStatus(unsigned int) override; // 0x007F51B0
    virtual unsigned int StatusActive() override; // 0x007F51D0

    void ChangeParent(SePtr<SeInstanceTransformNode >, SePtr<SeInstanceTransformNode >);  // 0x007EC640
    WeaponEffect_IceCannon();  // 0x007F4DD0 [scored]
    void EndAnimEffects(unsigned int);  // 0x007F5050
    int GetWeaponHitLevel();  // 0x007F50D0
    void CheckForParentChange(GameEffectAnimation*);  // 0x007F5200
    void UpdateAnimEffects(float);  // 0x007F5280
    void InitEffects();  // 0x007F5340
    void StartAnimEffects(GameEffectAnimation*);  // 0x007F55F0 [callgraph2]
    void IncrementStrength();  // 0x007F56C0

    unsigned int m_frozen; // +0xA0
    float m_strengthCooldown; // +0xA4
    GameEffectAnimation * m_pLevel3Anim; // +0xA8
    GameEffectAnimation * m_pLevel2Anim; // +0xAC
    float m_animTime; // +0xB0
    float m_animDuration; // +0xB4
    int m_animFinished; // +0xB8
    int m_animStopped; // +0xBC
    int m_level2AnimPlaying; // +0xC0
    int m_level3AnimPlaying; // +0xC4
};
