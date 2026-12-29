#pragma once
// A reaction definition (0x18 bytes each) and one queued on a racer's reaction service.
#include "Libraries/Race/Source/GenHashTable_AnimationHashes.h"

class Racer;

struct ReactionDefinition
{
	GenHashTable_AnimationHashes m_hash;
	int m_type;         // 0x19 the taunt
	int m_parameter;
	float m_priority;
	float m_playTime;
	float m_chance;
};

struct RacerPendingReaction
{
	// m_flags. Guessed: the names.
	enum
	{
		kPending_Ready = 1,
		kPending_Delayed = 2
	};

	RacerPendingReaction();     // empty, out of line
	~RacerPendingReaction();    // empty, out of line

	const ReactionDefinition* m_pDefinition;
	Racer* m_pOther;
	unsigned int m_flags;   // 1 ready, 2 waiting for a delay
	float m_timer;
};
