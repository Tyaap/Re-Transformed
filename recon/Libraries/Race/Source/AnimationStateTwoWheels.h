#pragma once
#include "GenHashTableAnimationHashes.h"
#include "AnimationState.h"

class AnimationControllerStream;

// Guessed: the names (behaviour). The phase of the animation state in m_phase (names kept from the old file-local consts).
enum AnimationStateTwoWheelsPhase
{
    AnimationStateTwoWheelsPhase_None = 0,
    AnimationStateTwoWheelsPhase_Intro = 1,
    AnimationStateTwoWheelsPhase_Middle = 2,
    AnimationStateTwoWheelsPhase_Outro = 4,
};

class AnimationStateTwoWheels : public ::AnimationState
{
public:
    virtual int OnEnter() override; // 0x008A0410
    virtual void OnExit() override; // 0x008A0570
    virtual void OnLosePriority() override; // 0x008A05C0
    virtual bool UpdateAnimWeights(float) override; // 0x008A0600

    AnimationStateTwoWheels(GenHashTable_AnimationHashes, char*);  // 0x008A03B0 [vtable-ref]
    unsigned int AdjustForDirection(unsigned int);  // 0x008A03F0

    unsigned int m_repeatCount; // +0x54
    int m_firstSet; // +0x58
    AnimationStateTwoWheelsPhase m_phase; // +0x5C
    int m_introStream; // +0x60
    int m_middleStream; // +0x64
    int m_outroStream; // +0x68
    AnimationControllerStream * m_streams[6]; // +0x6C
};
