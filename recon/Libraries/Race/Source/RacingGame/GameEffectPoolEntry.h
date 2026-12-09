#pragma once
#include "Libraries/Race/Source/GenHashTable_GameEffectHashes.h"

// One slot of GameEffectsManager's effect pool: the effect type's hash
// (GenHashTable_GameEffectHashes; GameEffectHash_None marks a free slot) and the pooled effect.

class GameEffect;

struct GameEffectPoolEntry
{
	enum
	{
		kFreeHash = GameEffectHash_None
	};

	// every slot starts free and empty (the manager constructor runs this over the whole pool)
	GameEffectPoolEntry() : m_hash(kFreeHash), m_pEffect(0) {}

	unsigned int m_hash; // +0x0
	GameEffect* m_pEffect; // +0x4
};
