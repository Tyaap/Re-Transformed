#pragma once
// Hand-written: a reaction definition (0x18 bytes each) and one queued on a racer's reaction service.
#include "Libraries/Race/Source/GenHashTableAnimationHashes.h"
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
	RacerPendingReaction();     // empty, out of line (the service's __vec_new takes it; folded at 0x004014E0)
	~RacerPendingReaction();    // empty, out of line (folded with the other empty functions at 0x0075B850)

	const ReactionDefinition* m_pDefinition;
	Racer* m_pOther;
	unsigned int m_flags;   // 1 ready, 2 waiting for a delay
	float m_timer;
};
