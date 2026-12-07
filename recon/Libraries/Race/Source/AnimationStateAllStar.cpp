// GetQueueTime() of both classes is not part of this decomp
// file and is not defined here.
// Identifiers that are not from the matched symbols
// (locals, the k* constants) are descriptive guesses.
// GenHashTable_AnimationHashes is only forward declared in Types.h; this file gives it a local stand-in definition of that size (one 32-bit hash) to be able to define the constructor (same as AnimationStateSuperSonic.cpp). Remove it once the real definition exists.
#include "AnimationStateAllStar.h"

#include "Libraries/Race/Source/Racer.h"
#include "RacerAnimParams.h"
#include "GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

AnimationStateAllStar::AnimationStateAllStar(GenHashTable_AnimationHashes stateHash, char* name)
	: AnimationStateSelector(stateHash, name, kSelectMode_SelectAnimToPlay)
{
}

int AnimationStateAllStar::SelectAnimToPlay()
{
	return HASH_Anim_PowerUp;
}

int AnimationStateAllStarAttack::SelectAnimToPlay()
{
	RacerAnimParams* const params = m_pParams;
	if (params != 0 && params->m_pRacer != 0)
	{
		params->m_pRacer->m_pendingAllStarAnim = 0;
	}
	return HASH_Anim_Attack;
}

extern const float g_AnimationStateAllStarAttack_QueueTime = 0.1f;           // 0x009C51C4

float AnimationStateAllStarAttack::GetQueueTime()
{
	return g_AnimationStateAllStarAttack_QueueTime;
}

// 0x0089E330 folded on PC with AnimationStateAllStarAttack::GetQueueTime
float AnimationStateAllStar::GetQueueTime()
{
	return g_AnimationStateAllStarAttack_QueueTime;
}
