// The state plays its three streams one after the other: stream 0 until it stops playing,
// stream 1 for a fixed time, then stream 2; it reports "finished" (false from
// UpdateAnimWeights) when stream 2 has stopped. The names "squash in / hold / recover" for the
// three are a reading of the class name only.
// Identifiers that are not from the matched symbols are
// descriptive guesses: m_phase, m_holdTimeLeft, g_squashHoldTime, the k* constants, the helper
// functions in the anonymous namespace, and parameter and local names.
// GenHashTable_AnimationHashes is only forward declared in Types.h; this file gives it a local stand-in definition of that size (one 32-bit hash) (same as AnimationStateSuperSonic.cpp). Remove it once the real definition exists.
#include "AnimationControllerStream.h"
#include "AnimationStateSquash.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// 0x00BAB414: time stream 1 is held for, a float in the writable data section
float g_squashHoldTime = 0.125f;                                                // 0x00BAB414

AnimationStateSquash::AnimationStateSquash(GenHashTable_AnimationHashes stateHash, char* name)
	: AnimationState(stateHash, name)
{
	m_phase = kPhase_None;
}

int AnimationStateSquash::OnEnter()
{
	AnimationState::OnEnter();

	m_phase = kPhase_None;
	if (m_numStreams > 0)
	{
		OnTriggerStream(kPhase_SquashIn);
		m_streamList[kPhase_SquashIn]->Trigger(1.0f, false);
		m_streamList[kPhase_SquashIn]->SetAnimWeight(1.0f);
		m_phase = kPhase_SquashIn;
		m_holdTimeLeft = g_squashHoldTime;
	}
	return 1;
}

void AnimationStateSquash::OnExit()
{
	for (int i = 0; i < m_numStreams; ++i)
	{
		OnStopStream(i);
		m_streamList[i]->StopTrigger();
		m_streamList[i]->SetAnimWeight(0.0f);
	}
	m_phase = kPhase_None;
}

void AnimationStateSquash::OnLosePriority()
{
	m_phase = kPhase_None;
	for (int i = 0; i < m_numStreams; ++i)
	{
		m_streamList[i]->StopTrigger();
		m_streamList[i]->SetAnimWeight(0.0f);
	}
}

bool AnimationStateSquash::UpdateAnimWeights(float deltaTime)
{
	bool active = false;

	if (m_pParams != 0)
	{
		active = true;
		switch (m_phase)
		{
		case kPhase_SquashIn:
			if (!m_streamList[kPhase_SquashIn]->IsPlaying())
			{
				m_streamList[kPhase_SquashIn]->StopTrigger();
				m_streamList[kPhase_SquashIn]->SetAnimWeight(0.0f);
				m_streamList[kPhase_Hold]->Trigger(1.0f, false);
				m_streamList[kPhase_Hold]->SetAnimWeight(1.0f);
				m_phase = kPhase_Hold;
			}
			break;

		case kPhase_Hold:
			m_holdTimeLeft -= deltaTime;
			if (m_holdTimeLeft < 0.0f)
			{
				m_streamList[kPhase_Hold]->StopTrigger();
				m_streamList[kPhase_Hold]->SetAnimWeight(0.0f);
				m_streamList[kPhase_Recover]->Trigger(1.0f, false);
				m_streamList[kPhase_Recover]->SetAnimWeight(1.0f);
				m_phase = kPhase_Recover;
			}
			break;

		case kPhase_Recover:
			if (!m_streamList[kPhase_Recover]->IsPlaying())
			{
				return false;
			}
			break;
		}
	}
	return active;
}
