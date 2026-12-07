#pragma once
#include "GenHashTableAnimationHashes.h"
#include "AnimationStateSelector.h"

class AnimationStateExplosion : public ::AnimationStateSelector
{
public:
    virtual int SelectAnimToPlay() override; // 0x0089ED00

    AnimationStateExplosion(GenHashTable_AnimationHashes, char*);  // 0x0089ECD0 [vtable-ref]
};
