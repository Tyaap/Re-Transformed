#pragma once
#include "GenHashTableAnimationHashes.h"
#include "AnimationStateSelector.h"

class AnimationStateCollision : public ::AnimationStateSelector
{
public:
    virtual ~AnimationStateCollision(); // 0x0089F7C0
    virtual float GetQueueTime() override; // 0x0089F800
    virtual int SelectAnimToPlay() override; // 0x0089F720

    AnimationStateCollision(GenHashTable_AnimationHashes, char*);  // 0x0089F690
    int GetCollisionAnim(int);  // 0x0089F6C0
};
