// Picks the animation for the explosion reaction from five bits of the owner's flag word: bit 2, 3, 0, 1 and 4, in that
// order of priority, each with its own animation hash (five globals). The choice is dropped (-1) while the vehicle
// transform service reports that its current transform is not this state, or when the animation does not have the
// stream (the animator state's virtual function says so). g_ExplosionAnim_* are descriptive (the five globals are not
// constants in the file: the values are written at load).
#include "AnimationStateExplosion.h"
#include "AnimationStateSelector.h"
#include "Animator.h"
#include "GenHashTable_AnimationHashes.h"
#include "VehicleAudioTweaks.h"

namespace
{
	const unsigned int kNone = 0xFFFFFFFF;
}

// one animation per direction bit
unsigned int s_ExplosionAnimations[5] = {  // 0x00BAAD04
	HASH_Anim_Explosion_Right,
	HASH_Anim_Explosion_Left,
	HASH_Anim_Shunt_Front_Medium,
	HASH_Anim_Shunt_Back_Medium,
	HASH_Anim_Flipout
};

inline GenHashTable_AnimationHashes AnimationHash(unsigned int value)
{
	return static_cast<GenHashTable_AnimationHashes>(value);
}

AnimationStateExplosion::AnimationStateExplosion(GenHashTable_AnimationHashes stateHash, char* name)
	: AnimationStateSelector(stateHash, name, kSelectMode_SelectAnimToPlay)
{
}

int AnimationStateExplosion::SelectAnimToPlay()
{
	unsigned int result = kNone;

	if (m_pParams == 0)
	{
		return static_cast<int>(result);
	}

	const unsigned int direction = m_pParams->m_request.m_blastDirection;
	if ((direction & eBlastDirection_Front) != 0)
	{
		result = s_ExplosionAnimations[2];
	}
	else if ((direction & eBlastDirection_Rear) != 0)
	{
		result = s_ExplosionAnimations[3];
	}
	else if ((direction & eBlastDirection_Left) != 0)
	{
		result = s_ExplosionAnimations[0];
	}
	else if ((direction & eBlastDirection_Right) != 0)
	{
		result = s_ExplosionAnimations[1];
	}
	else if ((direction & eBlastDirection_Up) != 0)
	{
		result = s_ExplosionAnimations[4];
	}
	else
	{
		result = kNone;
	}

	Animator* const owner = m_pAnimator;
	if (owner == 0)
	{
		return static_cast<int>(result);
	}

	Animator* const animator = owner->m_pVehicleAnimator;
	if (animator != 0)
	{
		AnimationStateSelector* const animatorState =
			static_cast<AnimationStateSelector*>(animator->GetAnimationState(AnimationHash(m_hash)));

		if (animatorState != 0 &&
			(animator->m_stateIndex <= 0 ||
				(animator->GetTopQueuedStateHash() == m_hash &&
					animator->m_entering == 1)))
		{
			if (animatorState->GetStreamIndex(static_cast<int>(result)) >= 0)
			{
				return static_cast<int>(result);
			}
		}
		return static_cast<int>(kNone);
	}
	return static_cast<int>(result);
}
