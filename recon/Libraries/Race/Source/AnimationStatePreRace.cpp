// The animation before the race starts: a selector with a table of four hashes.
// OnEnter runs the base state's entry with the variant probability at 0, then the selector's and
// leaves the probability at 0.5. UpdateAnimWeights keeps picking the next stream
// when the playing one ends.
// g_PreRaceAnimHashes is descriptive.
// GenHashTable_AnimationHashes is only forward declared in Types.h; a local stand-in of that size (one 32-bit hash) is given here, as in AnimationStateSquash.cpp.
#include "AnimationControllerStream.h"
#include "AnimationStatePreRace.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "GenHashTableAnimationHashes.h"

GenHashTable_AnimationHashes g_PreRaceAnimHashes[4] = {
	static_cast<GenHashTable_AnimationHashes>(HASH_Anim_PreRace_Idle),
	static_cast<GenHashTable_AnimationHashes>(0xC1B09C),
	static_cast<GenHashTable_AnimationHashes>(HASH_Anim_PreRace_Anim_02),
	static_cast<GenHashTable_AnimationHashes>(HASH_Anim_PreRace_Anim_03)
};     // 0x00BAC36C

namespace
{
	const int kAnimTableCount = 4;
	const unsigned int kProbabilityFlag = 1;
}

AnimationStatePreRace::AnimationStatePreRace(GenHashTable_AnimationHashes stateHash, char* name)
	: AnimationStateSelector(stateHash, name, kSelectMode_Probability)
{
	m_10 = kProbabilityFlag;
	SetAnimTable(g_PreRaceAnimHashes, kAnimTableCount);
}

int AnimationStatePreRace::OnEnter()
{
	AnimationState::OnEnter();
	m_variantProbability = 0.0f;
	const int result = AnimationStateSelector::OnEnter();
	m_variantProbability = 0.5f;
	return result;
}

bool AnimationStatePreRace::UpdateAnimWeights(float deltaTime)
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

		const int next = GetProbabilityStreamIndex();
		if (next >= 0)
		{
			m_currentStream = next;
			m_streamList[next]->Stop();
			m_streamList[next]->Trigger(1.0f, false);
			m_streamList[next]->SetAnimWeight(1.0f);
		}
	}
	return true;
}
