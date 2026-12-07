#pragma once
#include "Libraries/Race/Source/RacingGame/GenHashTable_GameEffectHashes.h"
// Hand-written. One slot of GameEffectsManager's effect pool (1024 of them from +0x94): the effect
// type's hash (GenHashTable_GameEffectHashes; 0xB94EAAD3 marks a free slot) and the pooled effect.
// Names are descriptive.

class GameEffect;

struct GameEffectPoolEntry
{
	enum
	{
		kFreeHash = GameEffectHash_None
	};

	// every slot starts free and empty (the manager constructor runs this over the whole pool)
	GameEffectPoolEntry() : m_hash(kFreeHash), m_pEffect(0) {}

	unsigned int m_hash;            // +0x0
	GameEffect* m_pEffect;        // +0x4
};
