// Selector mode 1. SelectAnimToPlay builds the list of reaction animations the character has for the
// reaction number in the owner (clamped to 0..27; each reaction has up to ten non-zero
// hashes in the character's table of 0x28 byte records) and chooses one by the owner's random
// number modulo the count; if that is the animation chosen last time and there is
// more than one it takes the next index after m_lastRandomIndex instead.
// The owner fields (reaction, random, character record, its character hash) are read raw. The last chosen animation is
// m_lastAnimHash.
// GenHashTable_AnimationHashes is only forward declared in Types.h; a local stand-in of that size (one 32-bit hash) is given here, as in AnimationStateSquash.cpp.
#include "AnimationStateSelectReactionFromPool.h"

#include "GameDatabase.h"
#include "Libraries/Race/Source/Racer.h"
#include "RacerAnimParams.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const int kMaxReaction = 0x1B;
	const unsigned int kAnimsPerReaction = 10;
}

AnimationStateSelectReactionFromPool::AnimationStateSelectReactionFromPool(GenHashTable_AnimationHashes stateHash, char* name)
	: AnimationStateSelector(stateHash, name, kSelectMode_SelectAnimToPlay)
{
	m_lastAnimHash = 0;
}

int AnimationStateSelectReactionFromPool::SelectAnimToPlay()
{
	const RacerAnimParams* const params = m_pParams;
	if (params == 0)
	{
		return 0;
	}

	const Racer* const racer = params->m_pRacer;
	if (racer == 0)
	{
		return 0;
	}

	const CharacterReactionAnims* const table =
		GameDatabase::GetCharacterReactAnims(racer->m_pRacerInfo->m_hash);
	if (table == 0)
	{
		return 0;
	}

	int reaction = params->m_current.m_reaction;
	if (reaction < 0)
	{
		reaction = 0;
	}
	else if (reaction > kMaxReaction)
	{
		reaction = kMaxReaction;
	}

	const int* const hashes = table->m_animHashes[reaction];

	int candidates[kAnimsPerReaction];
	int count = 0;
	for (unsigned int i = 0; i < kAnimsPerReaction; ++i)
	{
		if (hashes[i] != 0)
		{
			candidates[count] = hashes[i];
			++count;
		}
	}

	if (count != 0)
	{
		unsigned int pick = params->m_random % count;
		if (m_lastAnimHash == candidates[pick] && count > 1)
		{
			pick = (m_lastRandomIndex + 1) % count;
		}
		m_lastAnimHash = candidates[pick];
		return m_lastAnimHash;
	}
	return 0;
}