// The idle animations at the start line: a selector with its own table of four animation hashes;
// when the playing stream ends it picks the next one by GetProbabilityStreamIndex unless the byte asks for the state to end.
// g_StartLineAnimHashes is descriptive (four hashes).
// GenHashTable_AnimationHashes is only forward declared in Types.h; a local stand-in of that size (one 32-bit hash) is given here, as in AnimationStateSquash.cpp.
#include "AnimationControllerStream.h"
#include "AnimationStatePreRace.h"
#include "AnimationStateStartLine.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

GenHashTable_AnimationHashes g_StartLineAnimHashes[4] = {
	static_cast<GenHashTable_AnimationHashes>(HASH_Anim_Startline_Idle),
	static_cast<GenHashTable_AnimationHashes>(HASH_Anim_Startline_Idle_01),
	static_cast<GenHashTable_AnimationHashes>(HASH_Anim_Startline_Idle_02),
	static_cast<GenHashTable_AnimationHashes>(HASH_Anim_Startline_Idle_03)
};       // 0x00BAB070

namespace
{
	const int kAnimTableCount = 4;
	const unsigned int kProbabilityFlag = 2;
}

AnimationStateStartLine::AnimationStateStartLine(GenHashTable_AnimationHashes stateHash, char* name)
	: AnimationStateSelector(stateHash, name, kSelectMode_Probability)
{
	m_10 = kProbabilityFlag;
	SetAnimTable(g_StartLineAnimHashes, kAnimTableCount);
}

bool AnimationStateStartLine::UpdateAnimWeights(float deltaTime)
{
	if (m_currentStream < 0)
	{
		return false;
	}

	AnimationControllerStream* const current = m_streamList[m_currentStream];
	if (!current->IsPlaying())
	{
		current->StopTrigger();
		m_streamList[m_currentStream]->SetAnimWeight(0.0f);
		m_currentStream = -1;

		if (!m_exitRequested)
		{
			const int next = GetProbabilityStreamIndex();
			if (next >= 0)
			{
				m_currentStream = next;
				m_streamList[next]->Stop();
				m_streamList[next]->Trigger(1.0f, false);
				m_streamList[next]->SetAnimWeight(1.0f);
			}
		}
	}
	return m_currentStream >= 0;
}

// 0x008A0950 folded into AnimationStatePreRace::OnEnter on PC (identical code)
int AnimationStateStartLine::OnEnter()
{
	AnimationState::OnEnter();
	m_variantProbability = 0.0f;
	const int result = AnimationStateSelector::OnEnter();
	m_variantProbability = 0.5f;
	return result;
}
