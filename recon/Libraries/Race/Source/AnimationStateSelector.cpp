// Identifiers that are not from the matched symbols are descriptive guesses: all locals, the members m_selectMode,
// m_lastRandomIndex, m_currentStream, m_variantProbability, m_animTableCount and m_pAnimTable, the SelectMode
// enumerators, the k* constants and the helper functions in the anonymous namespace. What two of the owner object's values
// mean is not known (see below).
// GenHashTable_AnimationHashes is only forward declared in Types.h; the pointer given to SetAnimTable is used as an array of 32-bit hashes (animation name hashes), so this file gives it a local stand-in definition of that size (same as AnimationStateSuperSonic.cpp). Remove it once the real definition exists.
#include "AnimationControllerStream.h"

#include "AnimationStateSelector.h"
#include "RacerAnimParams.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "GenHashTableAnimationHashes.h"

// 0x00B6957C, state of the "draw" random number generator (xorshift 13/17/5)
#include "SuMTRand.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const int kNoStream = -1;

	const float kFidgetOwnerThreshold = 10.0f;
	const int kFidgetGroupSize = 4;
}

AnimationStateSelector::AnimationStateSelector(GenHashTable_AnimationHashes stateHash, char* name, int selectMode)
	: AnimationState(stateHash, name)
{
	m_variantProbability = 0.0f;
	m_lastRandomIndex = kNoStream;
	m_currentStream = kNoStream;
	m_animTableCount = 0;
	m_pAnimTable = 0;
	m_selectMode = selectMode;
}

void AnimationStateSelector::SetAnimTable(GenHashTable_AnimationHashes* table, int count)
{
	m_pAnimTable = table;
	m_animTableCount = count;
}

void AnimationStateSelector::Reset()
{
	AnimationState::Reset();
	m_variantProbability = 0.0f;
	m_currentStream = kNoStream;
	m_lastRandomIndex = kNoStream;
}

bool AnimationStateSelector::SelectNewAnimByPriority()
{
	const int current = m_currentStream;
	const int wanted = GetStreamIndex(SelectAnimToPlay());

	if (current == kNoStream)
	{
		return wanted != kNoStream;
	}
	if (wanted != current && wanted != kNoStream &&
		m_streamList[wanted]->m_priority > m_streamList[current]->m_priority)
	{
		return true;
	}
	return false;
}

int AnimationStateSelector::GetStreamIndex(int nameHash)
{
	if (nameHash != -1)
	{
		for (int i = 0; i < m_numStreams; i++)
		{
			if (m_streamList[i]->m_nameHash == static_cast<unsigned int>(nameHash))
			{
				return i;
			}
		}
	}
	return kNoStream;
}

int AnimationStateSelector::OnEnter()
{
	AnimationState::OnEnter();

	for (int i = 0; i < m_numStreams; i++)
	{
		m_streamList[i]->StopTrigger();
		m_streamList[i]->SetAnimWeight(0.0f);
	}

	int stream;
	switch (m_selectMode)
	{
	case kSelectMode_Random:
		stream = GetRandomStreamIndex();
		break;
	case kSelectMode_SelectAnimToPlay:
		stream = GetStreamIndex(SelectAnimToPlay());
		break;
	case kSelectMode_Probability:
		stream = GetProbabilityStreamIndex();
		break;
	default:
		return 0;
	}

	if (stream >= 0 && stream < m_numStreams)
	{
		m_currentStream = stream;
		m_streamList[stream]->Stop();
		m_streamList[stream]->Trigger(1.0f, false);
		m_streamList[stream]->SetAnimLooped(0);
		m_streamList[stream]->SetAnimWeight(1.0f);
		OnTriggerStream(stream);
		return 1;
	}
	return 0;
}

void AnimationStateSelector::OnExit()
{
	for (int i = 0; i < m_numStreams; i++)
	{
		m_streamList[i]->StopTrigger();
		m_streamList[i]->SetAnimWeight(0.0f);
		OnStopStream(i);
	}
	m_currentStream = kNoStream;
}

bool AnimationStateSelector::UpdateAnimWeights(float)
{
	if (m_currentStream >= 0)
	{
		AnimationControllerStream* const stream = m_streamList[m_currentStream];
		if (stream->m_pStreamNode != 0 &&
			stream->m_pStreamNode->m_playing != 0)
		{
			return true;
		}
		stream->StopTrigger();
		m_streamList[m_currentStream]->SetAnimWeight(0.0f);
		m_currentStream = kNoStream;
	}
	return false;
}

unsigned int AnimationStateSelector::GetRandomStreamIndex()
{
	if (m_numStreams == 0)
	{
		return 0;
	}

	const RacerAnimParams* const params = m_pParams;
	unsigned int draw;
	if (params != 0)
	{
		draw = params->m_random;
	}
	else
	{
		draw = RandDraw.genrand_u32();
	}

	int index = draw % static_cast<unsigned int>(m_numStreams);
	if (m_lastRandomIndex == index && m_numStreams > 1)
	{
		// never the same stream twice in a row
		index = (m_lastRandomIndex + 1) % m_numStreams;
	}
	m_lastRandomIndex = index;
	return index;
}

int AnimationStateSelector::GetProbabilityStreamIndex()
{
	if (m_pAnimTable == 0)
	{
		return 0;
	}

	// entry 0 of the table is the usual animation, the others are the variants
	const float chance = RandDraw.genrand_f32(0.0f, 1.0f);
	const int usualAnim = m_pAnimTable[0];

	if (m_currentStream < 0 ||
		m_streamList[m_currentStream]->m_nameHash == static_cast<unsigned int>(usualAnim))
	{
		if (chance <= m_variantProbability)
		{
			const int variantAnim = m_pAnimTable[1 + RandDraw.genrand_u32() % (m_animTableCount - 1)];
			m_variantProbability *= 0.5f;
			return GetStreamIndex(variantAnim);
		}
		m_variantProbability *= 1.5f;
	}
	return GetStreamIndex(usualAnim);
}

unsigned int AnimationStateFidget::GetRandomStreamIndex()
{
	const RacerAnimParams* const params = m_pParams;
	if (params != 0)
	{
		// normally one of the first four streams; while the owner's value is below the
		// threshold and there are 5 to 7 streams, one of those after the first four
		unsigned int range = kFidgetGroupSize;
		int first = 0;
		if (params->m_current.m_speed < kFidgetOwnerThreshold)
		{
			range = m_numStreams;
			if (m_numStreams > kFidgetGroupSize && m_numStreams <= 7)
			{
				range = m_numStreams - kFidgetGroupSize;
				first = kFidgetGroupSize;
			}
		}

		const unsigned int draw = params->m_random % range;
		int index = draw + first;
		if (index < m_numStreams)
		{
			if (m_lastRandomIndex == index && m_numStreams > 1)
			{
				index = static_cast<int>(draw + 1) % static_cast<int>(range) + first;
			}
			m_lastRandomIndex = index;
			return index;
		}
	}
	return static_cast<unsigned int>(-1);
}

int AnimationStateSelector::SelectAnimToPlay()
{
	return 0;
}
