#pragma once
#include "GenHashTableAnimationHashes.h"
#include "AnimationStateRaceEnd.h"

class AnimationStateRaceEndApplause : public ::AnimationStateRaceEnd
{
public:
    virtual bool UpdateAnimWeights(float) override; // 0x0068D5E0

    AnimationStateRaceEndApplause(GenHashTable_AnimationHashes, char*);  // 0x0089EF60 [vtable-ref]
};
