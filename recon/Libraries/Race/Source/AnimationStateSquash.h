#pragma once
#include "GenHashTableAnimationHashes.h"
#include "AnimationState.h"

class AnimationStateSquash : public ::AnimationState
{
public:
    // Guessed: the names (the old file-local consts). The phase, in m_phase; each is also the index in m_streamList of the stream that plays.
    enum
    {
        kPhase_None = -1,
        kPhase_SquashIn = 0,
        kPhase_Hold = 1,
        kPhase_Recover = 2
    };

    virtual int OnEnter() override; // 0x0089F470
    virtual void OnExit() override; // 0x0089F4D0
    virtual void OnLosePriority() override; // 0x0089F520
    virtual bool UpdateAnimWeights(float) override; // 0x0089F560

    AnimationStateSquash(GenHashTable_AnimationHashes, char*);  // 0x0089F440 [vtable-ref]

    int m_phase; // +0x54
    float m_holdTimeLeft; // +0x58
};
