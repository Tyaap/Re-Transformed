#pragma once
#include "GenHashTableAnimationHashes.h"
#include "AnimationStateSelector.h"

class AnimationStatePreRace : public ::AnimationStateSelector
{
public:
    virtual int OnEnter() override; // 0x008A0950
    virtual bool UpdateAnimWeights(float) override; // 0x008A0970

    AnimationStatePreRace(GenHashTable_AnimationHashes, char*);  // 0x008A08D0 [vtable-ref]
};
