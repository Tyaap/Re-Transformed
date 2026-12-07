#pragma once
#include "GenHashTableAnimationHashes.h"
#include "AnimationStateSelector.h"

class AnimationStateSuperSonic : public ::AnimationStateSelector
{
public:
    virtual int OnEnter() override; // 0x0089EC10
    virtual void OnExit() override; // 0x0089EC60
    virtual bool UpdateAnimWeights(float) override; // 0x0089EBD0
    virtual float GetQueueTime() override; // 0x0089EBB0
    virtual int SelectAnimToPlay() override; // 0x0089EBC0

    AnimationStateSuperSonic(GenHashTable_AnimationHashes, char*);  // 0x0089EB80 [vtable-ref]

    float m_timeInState; // +0x6C
};
