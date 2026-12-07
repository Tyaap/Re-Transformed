// The state looks up six streams by name hash at OnEnter. Which three it plays depends on the
// owner's flags: one set when bits 4..8 equal 0x10 ("first set", streams 0-2) and the
// other set (streams 3-5) otherwise. The three streams are played as intro, middle and outro;
// the middle one is repeated while the repeat count (bits 18-19 of the owner's flags) is above 1.
// m_phase: 0 = not started, 1 = intro, 2 = middle, 4 = outro. Phase 3 is never entered.
// Identifiers that are not from the matched symbols are
// descriptive guesses: m_repeatCount, m_firstSet, m_phase, m_introStream, m_middleStream,
// m_outroStream and m_streams (named in w31.overrides.csv), IsPlaying, kStream*
// hashes (the names behind the six hashes are not known), kOwner_*, AnimationStateTwoWheelsPhase and all locals.
// GenHashTable_AnimationHashes is only forward declared in Types.h; a local stand-in of that size (one 32-bit hash) is given here, as in AnimationStateSquash.cpp.
#include "AnimationControllerStream.h"
#include "AnimationStateTwoWheels.h"
#include "RacerAnimParams.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

inline GenHashTable_AnimationHashes AnimationHash(unsigned int value)
{
	const GenHashTable_AnimationHashes hash = static_cast<GenHashTable_AnimationHashes>(value);
	return hash;
}

namespace
{
	const unsigned int kOwner_RepeatShift = 18;
	const unsigned int kOwner_RepeatMask = 3;
	const unsigned int kOwner_SetMask = 0x1F0;
	const unsigned int kOwner_FirstSetValue = 0x10;
}

AnimationStateTwoWheels::AnimationStateTwoWheels(GenHashTable_AnimationHashes stateHash, char* name)
	: AnimationState(stateHash, name)
{
	m_phase = AnimationStateTwoWheelsPhase_None;
	m_repeatCount = 0;
	m_introStream = 0;
	m_firstSet = 1;
	m_middleStream = 1;
	m_outroStream = 2;
}

// the second set of three streams is used when this is not the first set; values that do not fit
// the six streams map to 0
unsigned int AnimationStateTwoWheels::AdjustForDirection(unsigned int index)
{
	if (m_firstSet == 0 && index < 3)
	{
		index += 3;
	}
	return index < 6 ? index : 0;
}

int AnimationStateTwoWheels::OnEnter()
{
	AnimationState::OnEnter();

	const RacerAnimParams* const params = m_pParams;

	m_phase = AnimationStateTwoWheelsPhase_None;
	for (int i = 0; i < m_numStreams; ++i)
	{
		m_streamList[i]->StopTrigger();
		m_streamList[i]->SetAnimWeight(0.0f);
	}

	m_streams[0] = GetMyStream(AnimationHash(HASH_Anim_Into_Explosion_Left));
	m_streams[1] = GetMyStream(AnimationHash(HASH_Anim_Explosion_Left));
	m_streams[2] = GetMyStream(AnimationHash(HASH_Anim_Outof_Explosion_Left));
	m_streams[3] = GetMyStream(AnimationHash(HASH_Anim_Into_Explosion_Right));
	m_streams[4] = GetMyStream(AnimationHash(HASH_Anim_Explosion_Right));
	m_streams[5] = GetMyStream(AnimationHash(HASH_Anim_Outof_Explosion_Right));

	m_repeatCount = (params->m_request.m_all >> kOwner_RepeatShift) & kOwner_RepeatMask;
	m_firstSet = (params->m_request.m_all & kOwner_SetMask) == kOwner_FirstSetValue;

	// the second set of streams unless the first is asked for
	int intro = 0;
	if (m_firstSet == 0)
	{
		intro = 3;
	}
	m_introStream = intro;
	int middle = 1;
	if (m_firstSet == 0)
	{
		middle = 4;
	}
	m_middleStream = middle;
	int outro = 2;
	if (m_firstSet == 0)
	{
		outro = 5;
	}
	m_outroStream = outro;

	if (m_streams[intro] != 0 && m_streams[middle] != 0 && m_streams[outro] != 0)
	{
		m_streams[intro]->Trigger(1.0f, false);
		m_streams[intro]->SetAnimWeight(1.0f);
		m_streams[intro]->SetAnimLooped(0);
		OnTriggerStream(intro);
		m_phase = AnimationStateTwoWheelsPhase_Intro;
		return 1;
	}
	return 0;
}

void AnimationStateTwoWheels::OnExit()
{
	for (int i = 0; i < m_numStreams; ++i)
	{
		OnStopStream(i);
		m_streamList[i]->StopTrigger();
		m_streamList[i]->SetAnimWeight(0.0f);
	}
	m_phase = AnimationStateTwoWheelsPhase_None;
}

void AnimationStateTwoWheels::OnLosePriority()
{
	m_phase = AnimationStateTwoWheelsPhase_None;
	for (int i = 0; i < m_numStreams; ++i)
	{
		m_streamList[i]->StopTrigger();
		m_streamList[i]->SetAnimWeight(0.0f);
	}
}

bool AnimationStateTwoWheels::UpdateAnimWeights(float deltaTime)
{
	bool result = false;
	if (m_pParams != 0)
	{
		result = true;
		switch (m_phase)
		{
		case AnimationStateTwoWheelsPhase_Intro:
			if (m_streams[m_introStream]->IsPlaying())
			{
				break;
			}
			m_streams[m_introStream]->StopTrigger();
			m_streams[m_introStream]->SetAnimWeight(0.0f);

			if (m_repeatCount > 1)
			{
				m_streams[m_middleStream]->Trigger(1.0f, false);
				m_streams[m_middleStream]->SetAnimWeight(1.0f);
				m_phase = AnimationStateTwoWheelsPhase_Middle;
				break;
			}

			m_streams[AdjustForDirection(m_outroStream)]->Trigger(1.0f, false);
			m_streams[AdjustForDirection(m_outroStream)]->SetAnimWeight(1.0f);
			m_phase = AnimationStateTwoWheelsPhase_Outro;
			break;

		case AnimationStateTwoWheelsPhase_Middle:
			if (m_streams[m_middleStream]->IsPlaying())
			{
				break;
			}
			--m_repeatCount;
			if (m_repeatCount > 1)
			{
				m_streams[AdjustForDirection(m_middleStream)]->Trigger(1.0f, false);
				m_streams[AdjustForDirection(m_middleStream)]->SetAnimWeight(1.0f);
				break;
			}

			m_streams[m_middleStream]->StopTrigger();
			m_streams[m_middleStream]->SetAnimWeight(0.0f);
			m_streams[m_outroStream]->Trigger(1.0f, false);
			m_streams[m_outroStream]->SetAnimWeight(1.0f);
			m_phase = AnimationStateTwoWheelsPhase_Outro;
			break;

		case AnimationStateTwoWheelsPhase_Outro:
			if (m_streams[m_outroStream]->IsPlaying())
			{
				break;
			}
			m_streams[m_outroStream]->StopTrigger();
			m_streams[m_outroStream]->SetAnimWeight(0.0f);
			return false;
		}
	}
	return result;
}
