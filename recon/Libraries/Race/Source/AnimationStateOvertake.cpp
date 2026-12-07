#include "AnimationStateOvertake.h"
#include "RacerAnimParams.h"
#include "GenHashTableAnimationHashes.h"

// 0x00B6957C, state of the "draw" random number generator (xorshift 13/17/5)
#include "SuMTRand.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

AnimationStateOvertake::AnimationStateOvertake(GenHashTable_AnimationHashes stateHash, char* name)
	: AnimationStateSelector(stateHash, name, kSelectMode_SelectAnimToPlay)
{
}

int AnimationStateOvertake::SelectAnimToPlay()
{
	const RacerAnimParams* const params = m_pParams;
	int result = -1;

	if (params != 0 && params->m_current.m_animOverride == m_hash)
	{
		result = params->m_current.m_reaction;
		if (static_cast<unsigned int>(result) == HASH_Anim_Overtake_Left)
		{
			if ((RandDraw.genrand_u32() & 1) != 0)
			{
				return static_cast<int>(HASH_Anim_Overtake_Left_02);
			}
		}
		else if (static_cast<unsigned int>(result) == HASH_Anim_Overtake_Right && (RandDraw.genrand_u32() & 1) != 0)
		{
			result = static_cast<int>(HASH_Anim_Overtake_Right_02);
		}
	}
	return result;
}