#pragma once
#include "GenHashTableAnimationHashes.h"
#include "AnimationStateSelector.h"

class AnimationStateRaceEndLose : public ::AnimationStateSelector
{
public:
    virtual int OnEnter() override; // 0x0089F190
    virtual bool UpdateAnimWeights(float) override; // 0x0089F220

    AnimationStateRaceEndLose(GenHashTable_AnimationHashes, char*);  // 0x0089EF90 [vtable-ref]

    float m_nextChangeTime; // +0x6C
};
