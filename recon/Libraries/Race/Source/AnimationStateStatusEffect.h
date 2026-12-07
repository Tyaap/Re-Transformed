#pragma once
#include "GenHashTableAnimationHashes.h"
#include "AnimationState.h"

// Guessed: the names (behaviour). The phase of the animation state in m_phase (names kept from the old file-local consts).
enum AnimationStateStatusEffectPhase
{
    AnimationStateStatusEffectPhase_None = 0,
    AnimationStateStatusEffectPhase_Playing = 1,
    AnimationStateStatusEffectPhase_Hold = 2,
    AnimationStateStatusEffectPhase_HoldUntilEnd = 3,
    AnimationStateStatusEffectPhase_Leaving = 4,
};

class AnimationStateStatusEffect : public ::AnimationState
{
public:
    virtual int OnEnter() override; // 0x0089E3E0
    virtual void OnExit() override; // 0x0089E450
    virtual void OnLosePriority() override; // 0x0089E4A0
    virtual void OnRestorePriority() override; // 0x0089E4E0
    virtual bool UpdateAnimWeights(float) override; // 0x0089E510
    virtual int ShouldWeExitState(); // 0x0089E370

    AnimationStateStatusEffect(GenHashTable_AnimationHashes, char*);  // 0x0089E340 [vtable-ref]

    AnimationStateStatusEffectPhase m_phase; // +0x54
    unsigned int m_effect; // +0x58
};
