#pragma once
#include "GenHashTableAnimationHashes.h"
#include "AnimationStateSelector.h"

class AnimationStateSelectReactionFromPool : public ::AnimationStateSelector
{
public:
    virtual int SelectAnimToPlay() override; // 0x0089F880

    AnimationStateSelectReactionFromPool(GenHashTable_AnimationHashes, char*);  // 0x0089F840 [vtable-ref]

    int m_lastAnimHash; // +0x6C
};
