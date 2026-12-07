// This function is written here as AnimationControllerStream::HasLoopedEnd (see below).
// The state has three streams (it does nothing without exactly three): stream 0 plays while the
// status effect is applied, stream 1 is the hold, stream 2 the way out. m_phase counts through
// 1 (stream 0), 2 (stream 1), 3 (stream 1, waiting for the effect to end), 4 (stream 2).
// m_effect remembers which status effect started the state, a 3-bit value in the owner's
// flag word (bits 11-13).
// Identifiers that are not from the matched symbols are
// descriptive guesses: m_phase and m_effect (named in w31.overrides.csv), kOwner_Flags,
// kEffect_Shift/Mask, kStreamNode_Playing, kStreamNode_LoopedEnd, IsPlaying, HasLoopedEnd, Stream,
// the AnimationStateStatusEffectPhase constants and all locals. "Reverse" is the original's class name; what it reverses
// is not known.
// GenHashTable_AnimationHashes is only forward declared in Types.h; this file gives it a local
// stand-in of that size (one 32-bit hash), as AnimationStateSquash.cpp does.
#include "AnimationControllerStream.h"
#include "AnimationStateReverse.h"
#include "AnimationStateStatusEffect.h"
#include "RacerAnimParams.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const int kStreamCount = 3;

	const unsigned int kEffect_Shift = 11;
	const unsigned int kEffect_Mask = 7;
	const unsigned int kOwner_ReverseFlag = 0x1000000;
}

AnimationStateStatusEffect::AnimationStateStatusEffect(GenHashTable_AnimationHashes stateHash, char* name)
	: AnimationState(stateHash, name)
{
	m_phase = AnimationStateStatusEffectPhase_None;
	m_effect = 0;
}

// Leave unless the effect that started the state is still the one applied.
int AnimationStateStatusEffect::ShouldWeExitState()
{
	const unsigned int effect = (m_pParams->m_request.m_all >> kEffect_Shift) & kEffect_Mask;
	if (effect != 0 && effect == m_effect)
	{
		return 0;
	}
	return 1;
}

// The reverse state stays while the owner has the flag and its effect is none or the remembered one.
int AnimationStateReverse::ShouldWeExitState()
{
	if ((m_pParams->m_request.m_all & kOwner_ReverseFlag) != 0)
	{
		const unsigned int effect = (m_pParams->m_request.m_all >> kEffect_Shift) & kEffect_Mask;
		if (effect == 0 || effect == m_effect)
		{
			return 0;
		}
	}
	return 1;
}

// the "looped to the end" value of a playing stream, 0 if it is not playing (a stream
// member; name guessed, declared in docs/Overrides.csv).
int AnimationControllerStream::HasLoopedEnd() const
{
	const SeInstanceAnimationStreamNode* const node = m_pStreamNode.Get();
	if (node != 0 && node->m_playing != 0)
	{
		return node->m_reachedEnd;
	}
	return 0;
}

int AnimationStateStatusEffect::OnEnter()
{
	AnimationState::OnEnter();

	m_phase = AnimationStateStatusEffectPhase_None;
	if (m_numStreams == kStreamCount)
	{
		m_streamList[0]->Trigger(1.0f, false);
		m_streamList[0]->SetAnimWeight(1.0f);
		OnTriggerStream(0);
		m_phase = AnimationStateStatusEffectPhase_Playing;
		m_effect = (m_pParams->m_request.m_all >> kEffect_Shift) & kEffect_Mask;
	}
	return 1;
}

void AnimationStateStatusEffect::OnExit()
{
	if (m_numStreams == kStreamCount)
	{
		for (int i = 0; i < kStreamCount; ++i)
		{
			m_streamList[i]->StopTrigger();
			m_streamList[i]->SetAnimWeight(0.0f);
			OnStopStream(i);
		}
	}
	m_phase = AnimationStateStatusEffectPhase_None;
}

void AnimationStateStatusEffect::OnLosePriority()
{
	m_phase = AnimationStateStatusEffectPhase_None;
	for (int i = 0; i < kStreamCount; ++i)
	{
		m_streamList[i]->StopTrigger();
		m_streamList[i]->SetAnimWeight(0.0f);
	}
}

void AnimationStateStatusEffect::OnRestorePriority()
{
	m_streamList[1]->Trigger(1.0f, false);
	m_streamList[1]->SetAnimWeight(1.0f);
	m_phase = AnimationStateStatusEffectPhase_Hold;
}

bool AnimationStateStatusEffect::UpdateAnimWeights(float deltaTime)
{
	bool active = false;
	// the params read once (the original keeps the pointer for the leaving phase's test)
	const RacerAnimParams* const params = m_pParams;
	if (m_numStreams == kStreamCount && params != 0)
	{
		active = true;
		switch (m_phase)
		{
		case AnimationStateStatusEffectPhase_Playing:
			if (!m_streamList[0]->IsPlaying())
			{
				m_streamList[0]->StopTrigger();
				m_streamList[0]->SetAnimWeight(0.0f);
				m_streamList[1]->Trigger(1.0f, false);
				m_streamList[1]->SetAnimWeight(1.0f);
				m_phase = AnimationStateStatusEffectPhase_Hold;
			}
			break;

		case AnimationStateStatusEffectPhase_Hold:
			if (!m_streamList[1]->IsPlaying())
			{
				m_streamList[1]->StopTrigger();
				m_streamList[1]->SetAnimWeight(0.0f);
				m_streamList[2]->Trigger(1.0f, false);
				m_streamList[2]->SetAnimWeight(1.0f);
				m_phase = AnimationStateStatusEffectPhase_Leaving;
				return true;
			}
			if (ShouldWeExitState() != 0)
			{
				m_phase = AnimationStateStatusEffectPhase_HoldUntilEnd;
				return true;
			}
			break;

		case AnimationStateStatusEffectPhase_HoldUntilEnd:
			if (!m_streamList[1]->IsPlaying() || m_streamList[1]->HasLoopedEnd() != 0)
			{
				m_streamList[1]->StopTrigger();
				m_streamList[1]->SetAnimWeight(0.0f);
				m_streamList[2]->Trigger(1.0f, false);
				m_streamList[2]->SetAnimWeight(1.0f);
				m_phase = AnimationStateStatusEffectPhase_Leaving;
				return true;
			}
			break;

		case AnimationStateStatusEffectPhase_Leaving:
			if (!m_streamList[2]->IsPlaying())
			{
				m_streamList[2]->StopTrigger();
				m_streamList[2]->SetAnimWeight(0.0f);
				const unsigned int effect = (params->m_request.m_all >> kEffect_Shift) & kEffect_Mask;
				if (effect != 0 && effect == m_effect)
				{
					m_streamList[0]->Trigger(1.0f, false);
					m_streamList[0]->SetAnimWeight(1.0f);
					m_phase = AnimationStateStatusEffectPhase_Playing;
					return true;
				}
				return false;
			}
			break;
		}
	}
	return active;
}
