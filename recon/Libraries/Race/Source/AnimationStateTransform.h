#pragma once
#include "GenHashTableAnimationHashes.h"
#include "AnimationStateSelector.h"

class AnimationStateTransform : public ::AnimationStateSelector
{
public:
    virtual bool SelectNewAnimByPriority() override; // 0x008A08A0
    virtual int SelectAnimToPlay() override; // 0x008A07F0

    AnimationStateTransform(GenHashTable_AnimationHashes, char*);  // 0x008A07C0 [vtable-ref]
};
