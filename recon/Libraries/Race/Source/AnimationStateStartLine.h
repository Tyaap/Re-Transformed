#pragma once
#include "GenHashTableAnimationHashes.h"
#include "AnimationStateSelector.h"

class AnimationStateStartLine : public ::AnimationStateSelector
{
public:
    virtual int OnEnter() override; // 0x008A0950
    virtual bool UpdateAnimWeights(float) override; // 0x0089EE80

    AnimationStateStartLine(GenHashTable_AnimationHashes, char*);  // 0x0089EE00 [vtable-ref]
};
