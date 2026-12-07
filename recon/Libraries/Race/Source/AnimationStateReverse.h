#pragma once
#include "GenHashTableAnimationHashes.h"
#include "AnimationStateStatusEffect.h"

class AnimationStateReverse : public AnimationStateStatusEffect
{
public:
    virtual int ShouldWeExitState() override; // 0x0089E390

    AnimationStateReverse(GenHashTable_AnimationHashes, char*);
};
