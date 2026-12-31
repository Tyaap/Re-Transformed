#pragma once
#include "GenHashTable_AnimationHashes.h"
#include "AnimationState.h"

// Guessed: the names (behaviour). The phase of the animation state in m_phase.
enum AnimationStateRaceEndPhase
{
	AnimationStateRaceEndPhase_None = 0,
	AnimationStateRaceEndPhase_First = 1,
	AnimationStateRaceEndPhase_Second = 2,
};

class AnimationStateRaceEnd : public AnimationState
{
public:
	virtual int OnEnter() override; // 0x0089F010
	virtual void OnExit() override; // 0x0089F060
	virtual void OnLosePriority() override; // 0x0089F0B0
	virtual bool UpdateAnimWeights(float) override; // 0x0089F0F0

	AnimationStateRaceEnd(GenHashTable_AnimationHashes stateHash, char* name);  // 0x0089EF30

	AnimationStateRaceEndPhase m_phase; // +0x54
};
