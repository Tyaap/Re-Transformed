#include "AnimationStateAllStar.h"
#include "Racer.h"
#include "RacerAnimParams.h"
#include "GenHashTable_AnimationHashes.h"
#include "VehicleAudioTweaks.h"

extern const float g_AnimationStateAllStarAttack_QueueTime = 0.1f;  // 0x009C51C4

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

float AnimationStateAllStarAttack::GetQueueTime()
{
	return g_AnimationStateAllStarAttack_QueueTime;
}

// 0x0089E330 folded on PC with AnimationStateAllStarAttack::GetQueueTime
float AnimationStateAllStar::GetQueueTime()
{
	return g_AnimationStateAllStarAttack_QueueTime;
}
