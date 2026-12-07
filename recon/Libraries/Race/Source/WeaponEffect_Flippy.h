#pragma once
#include "Libraries/Race/Source/RacingGame/eDriveMode.h"
#include "status_type.h"
#include "Libraries/Race/Source/RacingGame/WeaponEffect_Base.h"
#include "Libraries/Race/Source/RacingGame/GenHashTable_GameEffectHashes.h"

class GameEffectParticleSystem;
class WeaponSetup_Rocket;
namespace SlSimdMath { class SlVector4; }

class WeaponEffect_Flippy : public ::WeaponEffect_Base
{
public:
    // Guessed: the names (behaviour; the setup fields each phase reads). The phase, in m_phase: Start until the first
    // update; TransitionIn lifts and spins the racer over (m_flippyTransitionIn*); Flipped runs upside down until
    // m_flippyMaxTime, a stop or a collision; TransitionOut spins it back (m_flippyTransitionOut*); Reflip is a second
    // hit while Flipped (SetStatusEffect), which replays the transition in and ends; Finished clears status_Flippy.
    enum
    {
        kPhase_Start = 0,
        kPhase_TransitionIn = 1,
        kPhase_Flipped = 2,
        kPhase_TransitionOut = 3,
        kPhase_Reflip = 4,
        kPhase_Finished = 5
    };

    virtual ~WeaponEffect_Flippy() {} // 0x007F90D0
    virtual void InitialiseService() override; // 0x007D7580
    virtual void UpdateService(float) override; // 0x008B64B0
    virtual void SetStatusEffect(::status_type) override; // 0x007D7C90
    virtual void Reset() override; // 0x007D7320
    virtual void EffectEnabled() override; // 0x007D72B0
    virtual void UpdateEffect(float) override; // 0x007D7D20

    float GetMinSpeed() const;  // 0x007D7380
    void ApplySpin(float, float progress, float baseY, float x, float y, float z);
    float GetTotalTime() const;
    void GetLiftAxis(SlSimdMath::SlVector4 &axis);
    void SetFlipMode(unsigned int flip);  // no PC copy (in line in UpdateEffect)

    // GetTotalTime() const;  // 0x007D7350
    // GetMinSpeed() const;  // 0x007D7380
    // ApplySpin(float, float, float, float, float, float);  // 0x007D73D0
    void StopFlipEffect();  // 0x007D74B0
    void ReleaseStatusParticles();  // 0x007D74F0
    void OnTriggerHash(unsigned int);  // 0x007D7520
    // GetLiftAxis(::SlSimdMath::SlVector4&);  // 0x007D75D0
    void ApplyLift(float);  // 0x007D7720
    void UpdateParticleEffect();  // 0x007D7830 [file-fp]
    void StartTransitionPFX();  // 0x007D7980 [scored]
    void StartStatusPFX();  // 0x007D7B60 [scored]
    WeaponEffect_Flippy()  // 0x007F9080
        : WeaponEffect_Base(GameEffectHash_None)
    {
        m_phaseTime = 0.0f;
        m_phase = kPhase_Start;
        m_pSetup = 0;
        m_flipping = 0;
        m_landed = 0;
        m_pFlipParticles = 0;
        m_pTransitionParticles = 0;
        m_pStatusParticles = 0;
    }

    int m_phase; // +0xA0
    float m_phaseTime; // +0xA4
    ::eDriveMode m_driveModeAtHit; // +0xA8
    WeaponSetup_Rocket * m_pSetup; // +0xAC
    int m_flipping; // +0xB0
    int m_landed; // +0xB4
    GameEffectParticleSystem * m_pFlipParticles; // +0xB8
    GameEffectParticleSystem * m_pTransitionParticles; // +0xBC
    GameEffectParticleSystem * m_pStatusParticles; // +0xC0
    int m_triggerHit; // +0xC4
};
