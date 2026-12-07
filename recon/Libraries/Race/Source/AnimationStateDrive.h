#pragma once
#include "GenHashTableAnimationHashes.h"
#include "AnimationState.h"

class AnimationControllerStream;

// Guessed: the names (behaviour). The phase of the animation state in m_phase (names kept from the old file-local consts).
enum AnimationStateDrivePhase
{
    AnimationStateDrivePhase_Driving = 0,
    AnimationStateDrivePhase_Exiting = 1,
    AnimationStateDrivePhase_Stopped = 2,
};

class AnimationStateDrive : public ::AnimationState
{
public:
    virtual int OnEnter() override; // 0x0089FAF0
    virtual void OnLosePriority() override; // 0x0089FC50
    virtual void OnRestorePriority() override; // 0x0089FCA0
    virtual bool UpdateAnimWeights(float) override; // 0x008A0350
    virtual bool UpdateExitState(float) override; // 0x008A0290
    virtual bool HasStopped() const override; // 0x0089FAE0

    AnimationStateDrive(GenHashTable_AnimationHashes, char*);  // 0x0089FA70 [vtable-ref]
    void UpdateAnimLoop(float, float);  // 0x0089FCB0

    AnimationStateDrivePhase m_phase; // +0x54
    float m_exitTimer; // +0x58
    float m_lean; // +0x5C
    float m_brakeBlend; // +0x60
    char m_unknown64[0x4];
    float m_steerBlend; // +0x68
    float m_baseWeight; // +0x6C
    float m_speedBlend; // +0x70
    AnimationControllerStream * m_streams[6]; // +0x74
    int m_bScaleSpeed; // +0x8C
    float m_fMinSpeed; // +0x90
    float m_fMaxSpeed; // +0x94
    float m_fMinAnimSpeed; // +0x98
    float m_fMaxAnimSpeed; // +0x9C
};
