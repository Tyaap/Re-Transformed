#pragma once
#include "GenHashTable_AnimationHashes.h"
#include "AnimationState.h"

// Guessed: the names (behaviour). The phase of the animation state in m_phase.
enum AnimationStateSpinOutPhase
{
	AnimationStateSpinOutPhase_None = 0,
	AnimationStateSpinOutPhase_First = 1,
	AnimationStateSpinOutPhase_Second = 2,
	AnimationStateSpinOutPhase_Loop = 3,
	AnimationStateSpinOutPhase_Recover = 4,
};

class AnimationStateSpinOut : public AnimationState
{
public:
	virtual int OnEnter() override; // 0x0089E710
	virtual void OnExit() override; // 0x0089E7F0
	virtual void OnLosePriority() override; // 0x0089E850
	virtual bool UpdateAnimWeights(float) override; // 0x0089E8E0

	void SwitchAnim(unsigned int fromStream, unsigned int toStream, AnimationStateSpinOutPhase phase);

	AnimationStateSpinOut(GenHashTable_AnimationHashes stateHash, char* name);  // 0x0089E6C0
	void IncreaseSpins();  // 0x0089E700

	unsigned int m_spinsLeft; // +0x54
	unsigned int m_unknown58; // +0x58
	AnimationStateSpinOutPhase m_phase; // +0x5C
	unsigned int m_switchStream; // +0x60
	unsigned int m_nextStream; // +0x64
	AnimationStateSpinOutPhase m_nextPhase; // +0x68
	unsigned int m_spinCount; // +0x6C
};
